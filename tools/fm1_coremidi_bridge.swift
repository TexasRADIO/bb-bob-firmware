// Native CoreMIDI transport for the existing FM-1 two-stage updater.
// Protocol on stdin/stdout: LIST JSON, or LINK with S<hex> / R<hex> lines.
import CoreMIDI
import Foundation

func prop(_ object: MIDIObjectRef, _ key: CFString) -> String {
    var v: Unmanaged<CFString>?
    guard MIDIObjectGetStringProperty(object, key, &v) == noErr, let v else { return "" }
    return v.takeRetainedValue() as String
}
func endpoints(_ count: Int, _ get: (Int) -> MIDIEndpointRef) -> [MIDIEndpointRef] {
    count > 0 ? (0..<count).map(get).filter { $0 != 0 } : []
}
let sources = endpoints(Int(MIDIGetNumberOfSources()), MIDIGetSource)
let destinations = endpoints(Int(MIDIGetNumberOfDestinations()), MIDIGetDestination)
func named(_ xs: [MIDIEndpointRef]) -> [[String: String]] {
    xs.map { ["name": prop($0, kMIDIPropertyName), "manufacturer": prop($0, kMIDIPropertyManufacturer),
              "model": prop($0, kMIDIPropertyModel)] }
}
guard CommandLine.arguments.count >= 2 else { exit(2) }
if CommandLine.arguments[1] == "list" {
    let json = try JSONSerialization.data(withJSONObject: ["inputs": named(sources), "outputs": named(destinations)])
    FileHandle.standardOutput.write(json)
    print("")
    exit(0)
}
guard CommandLine.arguments.count == 8, CommandLine.arguments[1] == "link" else { exit(2) }
func matches(_ endpoint: MIDIEndpointRef, _ name: String, _ manufacturer: String, _ model: String) -> Bool {
    prop(endpoint, kMIDIPropertyName) == name &&
    prop(endpoint, kMIDIPropertyManufacturer) == manufacturer &&
    prop(endpoint, kMIDIPropertyModel) == model
}
let srcs = sources.filter { matches($0, CommandLine.arguments[2], CommandLine.arguments[4], CommandLine.arguments[5]) }
let dsts = destinations.filter { matches($0, CommandLine.arguments[3], CommandLine.arguments[6], CommandLine.arguments[7]) }
guard srcs.count == 1, dsts.count == 1 else { exit(3) }

final class Capture {
    let lock = NSLock()
    var pending = [UInt8]()
}
let capture = Capture()
var client = MIDIClientRef(), input = MIDIPortRef(), output = MIDIPortRef()
guard MIDIClientCreate("BB-BOB native USB transport" as CFString, nil, nil, &client) == noErr else { exit(4) }
let callback: MIDIReadProc = { list, refCon, _ in
    guard let refCon else { return }
    let state = Unmanaged<Capture>.fromOpaque(refCon).takeUnretainedValue()
    var packet = UnsafeMutablePointer(mutating: withUnsafePointer(to: list.pointee.packet) { $0 })
    state.lock.lock()
    for _ in 0..<Int(list.pointee.numPackets) {
        let bytes = withUnsafeBytes(of: packet.pointee.data) { Array($0.prefix(Int(packet.pointee.length))) }
        for b in bytes {
            if b == 0xF0 { state.pending = [b] }
            else if !state.pending.isEmpty {
                state.pending.append(b)
                if b == 0xF7 {
                    FileHandle.standardOutput.write(Data("R".utf8) + Data(state.pending.map { String(format: "%02x", $0) }.joined().utf8) + Data("\n".utf8))
                    state.pending = []
                }
            }
        }
        packet = MIDIPacketNext(packet)
    }
    state.lock.unlock()
}
guard MIDIInputPortCreate(client, "BB-BOB receive" as CFString, callback,
                          Unmanaged.passUnretained(capture).toOpaque(), &input) == noErr else { exit(5) }
guard MIDIPortConnectSource(input, srcs[0], nil) == noErr else { exit(6) }
guard MIDIOutputPortCreate(client, "BB-BOB send" as CFString, &output) == noErr else { exit(7) }
print("READY")
fflush(stdout)
while let line = readLine() {
    if line == "QUIT" { break }
    guard line.first == "S", line.count > 1 else { continue }
    let hex = String(line.dropFirst())
    guard hex.count % 2 == 0, hex.count <= 4096 else { continue }
    var bytes = [UInt8]()
    var cursor = hex.startIndex
    while cursor < hex.endIndex {
        let next = hex.index(cursor, offsetBy: 2)
        guard let b = UInt8(hex[cursor..<next], radix: 16) else { bytes = []; break }
        bytes.append(b)
        cursor = next
    }
    guard !bytes.isEmpty else { continue }
    let storage = UnsafeMutableRawPointer.allocate(byteCount: 4096, alignment: MemoryLayout<MIDIPacketList>.alignment)
    defer { storage.deallocate() }
    let plist = storage.bindMemory(to: MIDIPacketList.self, capacity: 1)
    let first = MIDIPacketListInit(plist)
    let added = bytes.withUnsafeBufferPointer { b in
        MIDIPacketListAdd(plist, 4096, first, 0, b.count, b.baseAddress!)
    }
    let status = added == nil ? OSStatus(-1) : MIDISend(output, dsts[0], plist)
    if status != noErr {
        FileHandle.standardError.write(Data("MIDI_SEND_ERROR \(status)\n".utf8))
        break
    }
    FileHandle.standardOutput.write(Data("T\n".utf8))
}
MIDIPortDisconnectSource(input, srcs[0])
MIDIPortDispose(input)
MIDIPortDispose(output)
MIDIClientDispose(client)
