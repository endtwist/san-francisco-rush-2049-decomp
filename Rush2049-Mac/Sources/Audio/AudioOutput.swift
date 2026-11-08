// Rush2049-Mac/Sources/Audio/AudioOutput.swift — CoreAudio output for gamecore's
// high-level MusyX mixer (docs/063 sec. 5).
//
// Pull model: an AVAudioSourceNode render block (CoreAudio real-time thread) calls
// the C bridge gc_audio_render() (gamecore/audio/audio_out.h), which copies float
// stereo frames out of a lock-free ring that the game thread fills through
// gc_audio_submit_task() each time the game starts a MusyX audio task. This file
// adds no game logic: what plays is whatever the ROM's MusyX engine wrote into the
// RDRAM mirror, synthesised by gamecore/audio/mixer.c.
//
// The bridge is linked: GameCoreBridge (gcb.c) wraps gamecore/audio/audio_out.h
// (gcb_audio_*), so the symbols are always present in the app.
//
// WHAT YOU HEAR: music and sfx are only as complete as the MusyX CPU engine port
// (docs/063 sec. 6). Today that engine (audio thread 0x8008AA40 -> 0x80013DEC,
// sequencer, SoundMacro VM, voice allocation) does not run natively, so no audio
// task reaches gcb_audio_submit_task and the output is silence (docs/061 sec. 7).
//
// Usage: AudioOutput.shared.start() at app start-up (main.swift).
// Env: RUSH_AUDIO=0 disables output; RUSH_AUDIO_GAIN=<linear> sets master gain.

import AVFoundation
import Foundation
import GameCoreBridge

final class AudioOutput {
    static let shared = AudioOutput()

    private var engine: AVAudioEngine?
    private var source: AVAudioSourceNode?
    private let maxChunk = 4096
    private let scratch: UnsafeMutablePointer<Float>
    private(set) var sampleRate: Double = 0
    private(set) var running = false

    private init() {
        scratch = UnsafeMutablePointer<Float>.allocate(capacity: 2 * 4096)
        scratch.initialize(repeating: 0, count: 2 * 4096)
    }

    /// Start output at the device's rate. Returns false when disabled (RUSH_AUDIO=0)
    /// or when the audio engine cannot start.
    @discardableResult
    func start() -> Bool {
        if running { return true }
        if ProcessInfo.processInfo.environment["RUSH_AUDIO"] == "0" { return false }
        let engine = AVAudioEngine()
        let hw = engine.outputNode.outputFormat(forBus: 0)
        let rate = hw.sampleRate > 0 ? hw.sampleRate : 48000
        guard let format = AVAudioFormat(standardFormatWithSampleRate: rate, channels: 2) else { return false }
        gcb_audio_init(rate, 1)   // GC_MIX_INTERP_SINC
        if let g = ProcessInfo.processInfo.environment["RUSH_AUDIO_GAIN"], let gain = Float(g) { gcb_audio_set_gain(gain) }
        let scratch = self.scratch, maxChunk = self.maxChunk
        let node = AVAudioSourceNode(format: format) { _, _, frameCount, abl -> OSStatus in
            let buffers = UnsafeMutableAudioBufferListPointer(abl)
            guard buffers.count >= 2,
                  let l = buffers[0].mData?.assumingMemoryBound(to: Float.self),
                  let r = buffers[1].mData?.assumingMemoryBound(to: Float.self) else { return noErr }
            var done = 0
            let total = Int(frameCount)
            while done < total {
                let n = min(maxChunk, total - done)
                _ = gcb_audio_render(scratch, Int32(n))            // zero-fills on underrun
                for i in 0..<n {
                    l[done + i] = scratch[2 * i]
                    r[done + i] = scratch[2 * i + 1]
                }
                done += n
            }
            return noErr
        }
        engine.attach(node)
        engine.connect(node, to: engine.mainMixerNode, format: format)
        do {
            try engine.start()
        } catch {
            NSLog("AudioOutput: AVAudioEngine start failed: \(error)")
            return false
        }
        self.engine = engine
        self.source = node
        sampleRate = rate
        running = true
        NSLog("AudioOutput: running at %.0f Hz (gamecore mixer; silent until the MusyX engine port submits tasks, docs/063)", rate)
        return true
    }

    /// Diagnostics for the debug line.
    var status: String {
        running ? "audio \(Int(sampleRate / 1000))k tasks \(gcb_audio_tasks()) buf \(gcb_audio_buffered())" : "audio off"
    }

    func stop() {
        engine?.stop()
        if let n = source { engine?.detach(n) }
        engine = nil
        source = nil
        running = false
    }
}
