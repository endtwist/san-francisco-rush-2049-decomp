import Cocoa
import Metal
import MetalKit

class AppDelegate: NSObject, NSApplicationDelegate {
    var window: NSWindow!
    var mtkView: MTKView!
    var game: Game!
    var input: SimpleInputHandler!
    var overlay: MenuOverlay!
    
    func applicationDidFinishLaunching(_ aNotification: Notification) {
        NSLog("Rush2049: didFinishLaunching")
        NSApp.setActivationPolicy(.regular)
        
        // Create window
        let screen = NSScreen.main!
        let size = NSSize(width: min(1500, screen.visibleFrame.width - 40),
                          height: min(940, screen.visibleFrame.height - 40))
        let frame = NSRect(x: (screen.frame.width - size.width) / 2,
                          y: (screen.frame.height - size.height) / 2,
                          width: size.width,
                          height: size.height)
        
        window = NSWindow(contentRect: frame,
                         styleMask: [.titled, .closable, .miniaturizable, .resizable],
                         backing: .buffered,
                         defer: false)
        window.title = "San Francisco Rush 2049"
        window.backgroundColor = .black
        window.isOpaque = true
        
        // Create Metal view
        let device = MTLCreateSystemDefaultDevice()!
        mtkView = MTKView(frame: frame, device: device)
        mtkView.device = device
        mtkView.delegate = self
        mtkView.colorPixelFormat = .bgra8Unorm
        mtkView.depthStencilPixelFormat = .depth32Float
        mtkView.clearColor = MTLClearColor(red: 0, green: 0, blue: 0, alpha: 1)
        mtkView.framebufferOnly = false          // in-app screenshots read the drawable back
        mtkView.preferredFramesPerSecond = 60    // game ticks are scheduled by wall time (Game.update)
        Screenshotter.shared.view = mtkView
        
        window.contentView = mtkView

        // UI overlay (ROM menus / HUD) on top of the Metal view
        overlay = MenuOverlay(frame: mtkView.bounds)
        overlay.autoresizingMask = [.width, .height]
        Screenshotter.shared.overlay = overlay
        mtkView.addSubview(overlay)

        // Setup game
        input = SimpleInputHandler()
        game = Game()
        game.inputHandler = input
        game.uiOverlay = overlay
        
        // Show window
        window.orderFront(nil)
        window.makeKey()
        NSApp.activate(ignoringOtherApps: true)
        
        // Audio: gamecore high-level mixer -> CoreAudio (docs/063). Silent until the
        // MusyX CPU engine port submits audio tasks (docs/061 sec. 7).
        AudioOutput.shared.start()

        // Start game loop
        game.run()
    }
    
    func applicationWillTerminate(_ aNotification: Notification) {
        game.quit()
    }
}

extension AppDelegate: MTKViewDelegate {
    func draw(in view: MTKView) {
        game.update()                       // reads held keys + key-down edges since the last frame
        input.update()                      // then clear the edges
        game.renderer.render(view, deltaTime: 1.0/60.0)
    }
    
    func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {}
}

if ProcessInfo.processInfo.environment["RUSH_SELFTEST"] == "physics" { exit(SelfTest.run()) }

// Explicit entry point (no nib/Info.plist, so the delegate must be set manually)
let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.regular)
app.run()
