const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const url=process.argv[2]||'http://127.0.0.1:49137/'
const errors=[]
async function check(browser,mobile){
  const viewport=mobile?{width:390,height:844}:{width:1280,height:720}
  const page=await browser.newPage({viewport,isMobile:mobile,hasTouch:mobile})
  const shot=id=>page.screenshot({path:'/tmp/swell-'+(mobile?'phone':'desktop')+'-'+id+'.png',timeout:12000})
  const phase=p=>page.waitForSelector('#ride[data-phase="'+p+'"]',{timeout:22000})
  page.on('pageerror',err=>{errors.push(err.message);console.log(err.message.slice(0,200))})
  page.on('console',m=>{if(m.type()==='error'||/GL_INVALID/.test(m.text())){errors.push(m.text());console.log(m.text().slice(0,280))}})
  page.on('response',r=>{if(!r.ok()&&r.status()!==304)errors.push([r.status(),r.url()])})
  await page.goto(url)
  await page.waitForSelector('#home',{timeout:18000})
  await shot('home')
  await page.click('#home [data-show=gear]')
  await page.click('#suits button:nth-child(4)')
  await page.click('#boards button:nth-child(2)')
  await page.click('#rotate')
  await shot('gear')
  await page.click('#gear .back')
  if(mobile){
    await page.setViewportSize({width:844,height:390})
    await shot('wide')
    await page.tap('#start')
    const cd=await page.context().newCDPSession(page)
    const point=async(id,i)=>{
      const b=await page.locator(id).boundingBox()
      return {id:i,x:b.x+b.width/2,y:b.y+b.height/2}
    }
    const w=await point('#paddle',1)
    const touch=(type,...touchPoints)=>cd.send('Input.dispatchTouchEvent',{type,touchPoints})
    await touch('touchStart',w)
    await phase('catch')
    await touch('touchStart',w,await point('#jump',2))
    await touch('touchEnd')
  }else{
    await page.click('#waves button:nth-child(3)')
    await page.keyboard.down('w')
    await phase('catch')
    await page.keyboard.press('Space')
    await page.keyboard.up('w')
  }
  await phase('surf')
  await page.waitForTimeout(950)
  await shot('surf')
  console.log(mobile?'touch':'keyboard',await page.innerText('#meters'))
  await page.click('#stop')
  await page.click('#pause [data-show=settings]')
  await page.click('#pref-camera')
  await page.click('#settings .back')
  await page.click('#resume')
  await page.waitForSelector('#ride')
  await page.keyboard.press('Escape')
  await page.click('#quit')
  await page.click('#start')
  await page.keyboard.press('s')
  await phase('skip')
  await page.close()
}
;(async()=>{
  const browser=await chromium.launch({channel:'chrome',headless:true,args:process.platform==='darwin'?['--use-angle=metal']:[]})
  try{
    await check(browser,false)
    await check(browser,true)
    assert.deepEqual(errors,[])
    console.log("OK",url)
  }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
