import assert from 'node:assert/strict';import fs from 'node:fs/promises';
import createBand from '../build/browser/bbswing.js';
const band=await createBand({wasmBinary:await fs.readFile(new URL('../build/browser/bbswing.wasm',import.meta.url))});
const load=async(name,fn)=>{const bytes=new Uint8Array(await fs.readFile(new URL('../release/'+name,import.meta.url))),ptr=band._malloc(bytes.length);band.HEAPU8.set(bytes,ptr);assert.equal(band[fn](ptr,bytes.length),1);return ptr};
await load('art.bank','_sw_host_art_bank');await load('voice.bank','_sw_host_show_bank');
band._sw_host_reset(301026);band._sw_host_panel_enable(1);band._sw_host_command(16,0);band._sw_host_command(0,1);
const pcm=band._malloc(1103*8),hashes=[];let nonfinite=0;
for(let n=0;n<600;n++){const frames=n&1?1103:1102;band._sw_host_render(pcm,frames);band._sw_host_visual_advance(25);for(let k=0;k<frames*2;k++)if(!Number.isFinite(band.HEAPF32[pcm/4+k]))nonfinite++;if(n%40===0){const p=band._sw_host_screen();let h=2166136261;for(let k=240*24;k<240*230;k++)h=Math.imul(h^band.HEAPU16[p/2+k],16777619);hashes.push(h>>>0)}}
const state=JSON.parse(band.UTF8ToString(band._sw_host_state()));assert.equal(state.classicsReady,50);assert.equal(state.callCount,103);assert.equal(nonfinite,0);assert.equal(state.panel.showbillPanel,0);assert.ok(new Set(hashes.slice(-5)).size>1);band._sw_host_command(0,0);console.log(JSON.stringify({revision:'R41',classics:50,calls:103,nonfinite,panel_yields_to_show:true,changing_native_frames:true,hashes}));
