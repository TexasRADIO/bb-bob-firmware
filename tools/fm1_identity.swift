// Read-only identity probe via CoreMIDI. No python-rtmidi or firmware write.
import CoreMIDI
import Foundation

final class Capture {
    let lock = NSLock()
    var pending = [UInt8]()
    var messages = [[UInt8]]()
}

func property(_ object: MIDIObjectRef, _ key: CFString) -> String {
    var value: Unmanaged<CFString>?
    guard MIDIObjectGetStringProperty(object, key, &value) == noErr, let value else { return "" }
    return value.takeRetainedValue() as String
}

func endpoints(_ count: Int, _ get: (Int) -> MIDIEndpointRef) -> [MIDIEndpointRef] {
    count > 0 ? (0..<count).map(get).filter { $0 != 0 } : []
}

let sources = endpoints(Int(MIDIGetNumberOfSources()), MIDIGetSource)
let destinations = endpoints(Int(MIDIGetNumberOfDestinations()), MIDIGetDestination)
let inputCandidates = sources.filter { property($0, kMIDIPropertyManufacturer) == "Big Beat" && property($0, kMIDIPropertyModel) == "FM-1" }
let outputCandidates = destinations.filter { property($0, kMIDIPropertyManufacturer) == "Big Beat" && property($0, kMIDIPropertyModel) == "FM-1" }
guard inputCandidates.count == 1 && outputCandidates.count == 1 else {
    fputs("Need exactly one Big Beat FM-1 MIDI pair; got \(inputCandidates.count)/\(outputCandidates.count)\n", stderr)
    exit(2)
}

let capture = Capture()
var client = MIDIClientRef()
guard MIDIClientCreate("BB-BOB read-only identity" as CFString, nil, nil, &client) == noErr else { exit(3) }
var input = MIDIPortRef()
let callback: MIDIReadProc = { packets, refCon, _ in
    guard let refCon else { return }
    let state = Unmanaged<Capture>.fromOpaque(refCon).takeUnretainedValue()
    var packet = packets.pointee.packet
    state.lock.lock()
    for i in 0..<Int(packets.pointee.numPackets) {
        let bytes = withUnsafeBytes(of: packet.data) { Array($0.prefix(Int(packet.length))) }
        for byte in bytes {
            if byte == 0xF0 { state.pending = [byte] }
            else if !state.pending.isEmpty {
                state.pending.append(byte)
                if byte == 0xF7 {
                    state.messages.append(state.pending)
                    state.pending = []
                }
            }
        }
        if i + 1 < Int(packets.pointee.numPackets) { packet = MIDIPacketNext(&packet).pointee }
    }
    state.lock.unlock()
}
guard MIDIInputPortCreate(client, "BB-BOB identity reply" as CFString, callback,
                          Unmanaged.passUnretained(capture).toOpaque(), &input) == noErr else { exit(4) }
guard MIDIPortConnectSource(input, inputCandidates[0], nil) == noErr else { exit(5) }
var output = MIDIPortRef()
guard MIDIOutputPortCreate(client, "BB-BOB identity query" as CFString, &output) == noErr else { exit(6) }

func send(_ bytes: [UInt8]) -> OSStatus {
    var packet = MIDIPacket()
    packet.timeStamp = 0
    packet.length = UInt16(bytes.count)
    withUnsafeMutableBytes(of: &packet.data) { data in
        for (index, byte) in bytes.enumerated() { data[index] = byte }
    }
    var list = MIDIPacketList(numPackets: 1, packet: packet)
    return MIDISend(output, outputCandidates[0], &list)
}

let query: [UInt8] = [0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7]
guard send(query) == noErr else { exit(7) }
Thread.sleep(forTimeInterval: 1.0)

func unpack7(_ bytes: [UInt8]) -> [UInt8] {
    var value = 0, bits = 0, result = [UInt8]()
    for byte in bytes {
        value |= Int(byte & 0x7F) << bits
        bits += 7
        while bits >= 8 {
            result.append(UInt8(value & 0xFF))
            value >>= 8
            bits -= 8
        }
    }
    return result
}

capture.lock.lock()
let messages = capture.messages
capture.lock.unlock()
MIDIPortDisconnectSource(input, inputCandidates[0])
MIDIPortDispose(input)
MIDIPortDispose(output)
MIDIClientDispose(client)
let identities = messages.compactMap { msg -> String? in
    guard msg.count >= 3, msg.first == 0xF0, msg.last == 0xF7 else { return nil }
    let data = unpack7(Array(msg.dropFirst().dropLast()))
    guard data.count == 34, data[0] == 0, data[1] == 0x59, data[2] == 0x11 else { return nil }
    let body = Array(data[6..<33].prefix { $0 != 0 })
    return String(bytes: body, encoding: .ascii)
}
let result: [String: Any] = ["pair": property(inputCandidates[0], kMIDIPropertyName),
                             "identities": identities,
                             "rawReplies": messages.map { $0.map { String(format: "%02x", $0) }.joined() }]
let json = try JSONSerialization.data(withJSONObject: result, options: [.prettyPrinted, .sortedKeys])
FileHandle.standardOutput.write(json)
print("")
if identities.count != 1 { exit(8) }
