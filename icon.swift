import AppKit
let path = CommandLine.arguments[1]
for n in [16,32,128,256,512] {
    for scale in [1,2] {
        let w = n*scale
        let image = NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:w,pixelsHigh:w,bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
        let ctx = NSGraphicsContext(bitmapImageRep:image)!
        NSGraphicsContext.current = ctx
        ctx.cgContext.scaleBy(x:CGFloat(w)/1024,y:CGFloat(w)/1024)
        let base=NSBezierPath(roundedRect:NSRect(x:65,y:65,width:894,height:894),xRadius:211,yRadius:211)
        base.addClip()
        func color(_ r:CGFloat,_ g:CGFloat,_ b:CGFloat)->NSColor{ NSColor(srgbRed:r,green:g,blue:b,alpha:1) }
        NSGradient(starting:color(1,0.84,0.54),ending:color(0.94,0.32,0.17))!.draw(in:base,angle:90)
        color(1,0.96,0.8).setFill()
        NSBezierPath(ovalIn:NSRect(x:565,y:566,width:243,height:243)).fill()
        let wave=NSBezierPath()
        wave.move(to:NSPoint(x:0,y:0))
        wave.line(to:NSPoint(x:0,y:345))
        wave.curve(to:NSPoint(x:700,y:545),controlPoint1:NSPoint(x:230,y:342),controlPoint2:NSPoint(x:363,y:941))
        wave.curve(to:NSPoint(x:1040,y:476),controlPoint1:NSPoint(x:486,y:673),controlPoint2:NSPoint(x:320,y:120))
        wave.line(to:NSPoint(x:1040,y:0))
        wave.close()
        NSGradient(starting:color(0.01,0.088,0.145),ending:color(0.024,0.63,0.62))!.draw(in:wave,angle:90)
        let spray=NSBezierPath()
        spray.move(to:NSPoint(x:91,y:237))
        spray.curve(to:NSPoint(x:566,y:611),controlPoint1:NSPoint(x:350,y:310),controlPoint2:NSPoint(x:321,y:572))
        spray.curve(to:NSPoint(x:91,y:237),controlPoint1:NSPoint(x:338,y:709),controlPoint2:NSPoint(x:335,y:407))
        color(0.94,1,0.91).setFill()
        spray.fill()
        let name="icon_\(n)x\(n)"+(scale==1 ? "" : "@2x")+".png"
        try image.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:path+"/"+name))
    }
}
