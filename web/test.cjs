const assert = require('node:assert/strict')
const wasm = new WebAssembly.Module(require('node:fs').readFileSync(__dirname+'/../docs/game.wasm'))
const game = new WebAssembly.Instance(wasm,{wasi_snapshot_preview1:{fd_close:()=>8,fd_write:()=>8,fd_seek:()=>8}}).exports
game._initialize()
const state=()=>new Float32Array(game.memory.buffer,game.status(),35)
function until(test,weight=1){
  for(let i=0;i<180;i++){
    game.stepGame(0,weight,0,12)
    if(test(state()))return
  }
  throw Error('Timed out at '+state().join(','))
}
for(let wave=0;wave<5;wave++)for(let board=0;board<4;board++){
  game.command(7,0)
  game.command(1,wave)
  game.command(3,board)
  game.command(0,0)
  assert.equal(state()[7],wave)
  until(s=>s[0]===1)
  game.stepGame(0,1,1,8)
  until(s=>s[0]===3,0)
  assert.equal(state()[1],0)
  const data=new Uint32Array(game.memory.buffer,game.draw(1.6,.02,0),9)
  assert.ok(data[2]>100)
}
game.command(7,0)
game.command(1,0)
game.command(0,0)
game.stepGame(0,-1,0,1)
until(s=>s[7]===1,0)
game.stepGame(0,0,1,4)
assert.equal(state()[1],1)
until(s=>s[1]===3 && s[12]<.68)
game.stepGame(0,0,1,4)
until(s=>s[1]===0)
assert.equal(state()[0],0)
console.log("WASM: 20 takeoffs, pass, wipeout and remount OK")
