export async function makeRenderer(canvas,api){
  const gl=canvas.getContext("webgl2",{antialias:false,alpha:false,powerPreference:"high-performance"})
  if(!gl) throw Error("Браузер не включил WebGL 2. Проверьте аппаратное ускорение.")
  const image=async src=>{const img=new Image;img.src=src;await img.decode();return img}
  const [shaders,cove,foam]=await Promise.all([fetch("shaders.json").then(r=>r.json()),image("Cove.png"),image("Foam.png")])
  const array=gl.ARRAY_BUFFER,elem=gl.ELEMENT_ARRAY_BUFFER,tex=gl.TEXTURE_2D
  const linear=gl.LINEAR,nearest=gl.NEAREST,repeat=gl.REPEAT,edge=gl.CLAMP_TO_EDGE
  function texture(slot,wrap,min=linear){
    const t=gl.createTexture();gl.activeTexture(gl.TEXTURE0+slot);gl.bindTexture(tex,t)
    gl.texParameteri(tex,gl.TEXTURE_WRAP_S,wrap);gl.texParameteri(tex,gl.TEXTURE_WRAP_T,wrap)
    gl.texParameteri(tex,gl.TEXTURE_MIN_FILTER,min);gl.texParameteri(tex,gl.TEXTURE_MAG_FILTER,min===nearest?nearest:linear)
    return t
  }
  const noise=new Uint8Array(256*256*4)
  let seed=812
  for(let i=0;i<noise.length;i++){seed=(Math.imul(seed,1664525)+1013904223)|0;noise[i]=seed>>>24}
  texture(0,repeat,gl.LINEAR_MIPMAP_LINEAR)
  gl.texImage2D(tex,0,gl.RGBA,256,256,0,gl.RGBA,gl.UNSIGNED_BYTE,noise);gl.generateMipmap(tex)
  for(const [index,img] of [[1,cove],[3,foam]]){
    texture(index,index===1?edge:repeat,gl.LINEAR_MIPMAP_LINEAR)
    gl.texImage2D(tex,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,img);gl.generateMipmap(tex)
  }
  const size=768,shadow=texture(2,edge)
  gl.texImage2D(tex,0,gl.DEPTH_COMPONENT24,size,size,0,gl.DEPTH_COMPONENT,gl.UNSIGNED_INT,null)
  gl.texParameteri(tex,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE)
  gl.texParameteri(tex,gl.TEXTURE_COMPARE_FUNC,gl.LEQUAL)
  const fb=gl.createFramebuffer()
  gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,tex,shadow,0)
  gl.drawBuffers([gl.NONE]);gl.readBuffer(gl.NONE)
  if(gl.checkFramebufferStatus(gl.FRAMEBUFFER)!==gl.FRAMEBUFFER_COMPLETE)throw Error('Не удалось создать карту теней')
  gl.bindFramebuffer(gl.FRAMEBUFFER,null)
  const W=354,H=399,cell=.104,center=104
  const floatFilter=gl.getExtension("OES_texture_float_linear")?linear:nearest
  for(const slot of [4,5]){
    texture(slot,edge,floatFilter);gl.texStorage2D(tex,1,gl.R32F,176,176)
  }
  texture(6,edge,nearest);gl.texStorage2D(tex,1,gl.RGBA32F,3,W)
  const view=gl.createBuffer()
  gl.bindBuffer(gl.UNIFORM_BUFFER,view);gl.bufferData(gl.UNIFORM_BUFFER,192,gl.DYNAMIC_DRAW)
  gl.bindBufferBase(gl.UNIFORM_BUFFER,0,view)
  const programs={}
  for(const [name,stages] of Object.entries(shaders)){
    const p=gl.createProgram()
    for(const [i,src] of stages.entries()){
      const shader=gl.createShader(i?gl.FRAGMENT_SHADER:gl.VERTEX_SHADER)
      gl.shaderSource(shader,src);gl.compileShader(shader)
      if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(name+" "+i+" "+gl.getShaderInfoLog(shader))
      gl.attachShader(p,shader);gl.deleteShader(shader)
    }
    gl.linkProgram(p)
    if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(name+" "+gl.getProgramInfoLog(p))
    gl.useProgram(p)
    const block=gl.getUniformBlockIndex(p,"View")
    if(block!==gl.INVALID_INDEX)gl.uniformBlockBinding(p,block,0)
    ;["tex","photo","shadowmap","foamTex","field","ripple","slices"].forEach((key,i)=>gl.uniform1i(gl.getUniformLocation(p,key),i))
    gl.uniform1f(gl.getUniformLocation(p,"cell"),cell)
    programs[name]=p
  }
  const grid=new Float32Array(W*H*4),faces=new Uint32Array((W-1)*(H-1)*6)
  let cursor=0
  for(let i=0;i<W;i++){
    let x=(i-center)*cell
    if(x>9)x+=.000085*((x-9)/cell)**2.88
    if(x< -5)x-=.00068*((-5-x)/cell)**3.3
    for(let j=0;j<H;j++){
      const n=i*H+j,q=Math.min(1,Math.max(0,1-(j-88)/88))
      const tail=Math.max(0,j-176)
      let dz=tail*.128+.00066*Math.max(0,tail-138)**3.13
      if(j<88)dz=(j-88)*.185-.002*Math.max(0,54-j)**3.08
      grid.set([x,q,dz,i],n*4)
      if(i&&j){faces.set([n-H-1,n-H,n,n-H-1,n,n-1],cursor);cursor+=6}
    }
  }
  function mesh(isOcean=false){
    const vao=gl.createVertexArray(),vb=gl.createBuffer(),ib=gl.createBuffer()
    gl.bindVertexArray(vao);gl.bindBuffer(array,vb);gl.bindBuffer(elem,ib)
    for(let j=0;j<(isOcean?1:3);j++){
      gl.enableVertexAttribArray(j)
      gl.vertexAttribPointer(j,4,gl.FLOAT,false,isOcean?16:48,j*16)
    }
    let count=0
    if(isOcean){gl.bufferData(array,grid,gl.STATIC_DRAW);gl.bufferData(elem,faces,gl.STATIC_DRAW);count=faces.length}
    return {
      update(data,start){
        const buf=api.memory.buffer;count=data[start+3]
        gl.bindVertexArray(vao);gl.bindBuffer(array,vb)
        gl.bufferData(array,new Uint8Array(buf,data[start],data[start+1]*48),gl.STREAM_DRAW)
        gl.bufferData(elem,new Uint32Array(buf,data[start+2],count),gl.STREAM_DRAW)
      },
      draw(program){
        gl.useProgram(programs[program]);gl.bindVertexArray(vao);gl.drawElements(gl.TRIANGLES,count,gl.UNSIGNED_INT,0)
      }
    }
  }
  const ocean=mesh(true),actor=mesh(),drops=mesh()
  gl.depthFunc(gl.LEQUAL);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA)
  const shifts=Object.values(programs).map(p=>[p,gl.getUniformLocation(p,"framing")])
  let lastFrame=""
  return function render(dt,look,screen){
    // Off-axis framing keeps the board in view above the portrait gear panel.
    const aspect=canvas.width/canvas.height,frame=screen+aspect
    if(lastFrame!==frame){
      lastFrame=frame
      const gear=screen==="gear",home=screen==="home"
      const narrow=aspect<1?Math.max(.725,.6/aspect):0
      for(const [program,location] of shifts){
        if(!location)continue
        gl.useProgram(program)
        gl.uniform2f(location,gear?-.70*narrow:home?-.43*narrow:0,aspect>=1?0:gear?.47:home?-.20:0)
      }
    }
    const layout=api.draw(canvas.width/canvas.height,dt,+look)
    const data=new Uint32Array(api.memory.buffer,layout,9)
    gl.bufferSubData(gl.UNIFORM_BUFFER,0,new Float32Array(api.memory.buffer,data[0],48))
    actor.update(data,1);drops.update(data,5)
    gl.activeTexture(gl.TEXTURE6)
    gl.texSubImage2D(tex,0,0,0,3,W,gl.RGBA,gl.FLOAT,new Float32Array(api.memory.buffer,api.sectionData(W,cell,center),W*12))
    for(const i of [4,5]){
      gl.activeTexture(gl.TEXTURE0+i)
      gl.texSubImage2D(tex,0,0,0,176,176,gl.RED,gl.FLOAT,new Float32Array(api.memory.buffer,api.field(5-i),176*176))
    }
    gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.viewport(0,0,size,size)
    gl.enable(gl.DEPTH_TEST);gl.clear(gl.DEPTH_BUFFER_BIT);actor.draw("shadow")
    gl.bindFramebuffer(gl.FRAMEBUFFER,null);gl.viewport(0,0,canvas.width,canvas.height)
    gl.clear(gl.DEPTH_BUFFER_BIT);gl.disable(gl.DEPTH_TEST);gl.useProgram(programs.sky)
    gl.bindVertexArray(null);gl.drawArrays(gl.TRIANGLES,0,3)
    gl.enable(gl.DEPTH_TEST);ocean.draw("water");actor.draw("solid")
    gl.enable(gl.BLEND);gl.depthMask(false);drops.draw("spray");gl.depthMask(true);gl.disable(gl.BLEND)
  }
}
