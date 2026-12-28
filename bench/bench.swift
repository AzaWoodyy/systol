// bench launch SECS EXE ARGS...            -> one launch: window time, calm time, CPU spent, memory at the end
// bench watch WARMUP SECS PID|-- EXE ARGS  -> steady state of a process tree
// Reads only process counters and window rectangles: no pixels, no titles.
import Foundation
import CoreGraphics
import AppKit
var tb = mach_timebase_info_data_t(); mach_timebase_info(&tb)
let tick = Double(tb.numer) / Double(tb.denom) / 1e9
func now() -> Double { Double(mach_absolute_time()) * tick }
struct Use { var cpu = 0.0, mem = 0.0, wake = 0.0, nj = 0.0; var procs = 0, threads = 0; var ins = 0.0 }
func kids(_ p: pid_t) -> [pid_t] {
    var b = [pid_t](repeating: 0, count: 512)
    let n = proc_listchildpids(p, &b, Int32(b.count * 4)); return n > 0 ? Array(b.prefix(Int(n))).filter { $0 > 0 } : []
}
func tree(_ p: pid_t) -> [pid_t] { [p] + kids(p).flatMap(tree) }
func per(_ p: pid_t) -> Use? {
    var r = rusage_info_v6()
    let ok = withUnsafeMutablePointer(to: &r) { q in q.withMemoryRebound(to: rusage_info_t?.self, capacity: 1) { proc_pid_rusage(p, RUSAGE_INFO_V6, $0) } }
    if ok != 0 { return nil }
    var t = proc_taskinfo(); _ = proc_pidinfo(p, PROC_PIDTASKINFO, 0, &t, Int32(MemoryLayout<proc_taskinfo>.size))
    return Use(cpu: Double(r.ri_user_time + r.ri_system_time) * tick, mem: Double(r.ri_phys_footprint) / 1048576,
               wake: Double(r.ri_pkg_idle_wkups + r.ri_interrupt_wkups), nj: Double(r.ri_energy_nj), procs: 1, threads: Int(t.pti_threadnum), ins: Double(r.ri_instructions))
}
func use(_ p: pid_t) -> Use {
    tree(p).compactMap(per).reduce(into: Use()) { $0.cpu += $1.cpu; $0.mem += $1.mem; $0.wake += $1.wake; $0.nj += $1.nj; $0.procs += 1; $0.threads += $1.threads }
}
func window(_ root: pid_t) -> Bool {
    let ps = Set(tree(root))
    let l = CGWindowListCopyWindowInfo([.optionOnScreenOnly, .excludeDesktopElements], kCGNullWindowID) as? [[String: Any]] ?? []
    return l.contains { w in
        guard let p = w[kCGWindowOwnerPID as String] as? pid_t, ps.contains(p), (w[kCGWindowLayer as String] as? Int) == 0,
              (w[kCGWindowAlpha as String] as? Double ?? 0) > 0, let b = w[kCGWindowBounds as String] as? [String: Double] else { return false }
        return b["Width"]! > 300 && b["Height"]! > 300
    }
}
/// Share of the app's window hidden by the single largest window in front of it.
func covered(_ root: pid_t) -> Double {
    let ps = Set(tree(root)); var above: [CGRect] = []
    for w in CGWindowListCopyWindowInfo([.optionOnScreenOnly, .excludeDesktopElements], kCGNullWindowID) as? [[String: Any]] ?? [] {
        guard (w[kCGWindowLayer as String] as? Int) == 0, (w[kCGWindowAlpha as String] as? Double ?? 0) > 0, let d = w[kCGWindowBounds as String] as? NSDictionary, let r = CGRect(dictionaryRepresentation: d) else { continue }
        if ps.contains(w[kCGWindowOwnerPID as String] as? pid_t ?? 0), r.width > 300, r.height > 300 { return above.map { let i = $0.intersection(r); return i.isNull ? 0 : i.width * i.height / (r.width * r.height) }.max() ?? 0 }
        above.append(r)
    }
    return 1
}
func start(_ a: [String]) -> pid_t {
    var pid: pid_t = 0; var fa: posix_spawn_file_actions_t?; posix_spawn_file_actions_init(&fa)
    posix_spawn_file_actions_addopen(&fa, 1, "/dev/null", O_WRONLY, 0); posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", O_WRONLY, 0)
    // An app opened from the Finder gets these from macOS. Here nobody else sets them.
    let bundle = a[0].components(separatedBy: "/Contents/MacOS/")[0]
    for (k, v) in NSDictionary(contentsOfFile: bundle + "/Contents/Info.plist")?["LSEnvironment"] as? [String: String] ?? [:] { setenv(k, v, 1) }
    let argv = a.map { strdup($0) } + [nil]
    precondition(posix_spawn(&pid, a[0], &fa, nil, argv, environ) == 0, "spawn"); return pid
}
func stop(_ p: pid_t) {
    let all = tree(p); kill(p, SIGTERM); let t = now()
    while now() - t < 8 { var s: Int32 = 0; waitpid(p, &s, WNOHANG); if all.allSatisfy({ kill($0, 0) != 0 }) { return }; usleep(50_000) }
    all.forEach { kill($0, SIGKILL) }; var s: Int32 = 0; waitpid(p, &s, 0); print("forced")
}
func f(_ x: Double, _ d: Int = 1) -> String { String(format: "%.\(d)f", x) }
let a = Array(CommandLine.arguments.dropFirst())
if a[0] == "each" {   // bench each SECS PID: the same counters, one line per process
    let secs = Double(a[1])!, p = pid_t(a[2])!; let ps = tree(p); let b = ps.map(per), t = now(); usleep(UInt32(secs * 1e6)); let d = now() - t
    for (i, q) in ps.enumerated() { guard let x = b[i], let y = per(q) else { continue }
        var n = [CChar](repeating: 0, count: 4096); proc_pidpath(q, &n, 4096); let name = String(cString: n).split(separator: "/").last ?? "?"
        if name == "sh" { continue }
        print("\(name) cpu%=\(f((y.cpu - x.cpu) / d * 100, 2)) mem=\(f(y.mem)) wake/s=\(f((y.wake - x.wake) / d)) mW=\(f((y.nj - x.nj) / d / 1e6, 2)) threads=\(y.threads) Mi/s=\(f((y.ins - x.ins) / d / 1e6, 2))") }
    print("covered=\(f(covered(p), 2))")
    exit(0)
}
if a[0] == "launch" {
    let secs = Double(a[1])!; let t0 = now(); let p = start(Array(a[2...])); var win = -1.0; var calm = -1.0
    var hist: [(Double, Double)] = []
    while now() - t0 < secs {
        if win < 0 { if window(p) { win = now() - t0 }; usleep(2_000) } else { usleep(20_000) }
        let t = now() - t0; let c = use(p).cpu; hist.append((t, c))
        // calm: the first moment after the window from which the next second costs under 5 % of a core
        if win > 0, calm < 0 { while let h = hist.first, h.0 < win { hist.removeFirst() }
            if let h = hist.first, t - h.0 >= 1 { if c - h.1 < 0.05 { calm = h.0 } else { hist.removeFirst() } } }
    }
    let u = use(p); let cov = covered(p); stop(p)
    print("window_ms=\(f(win * 1000, 0)) calm_ms=\(f(calm * 1000, 0)) cpu_s=\(f(u.cpu, 2)) mem=\(f(u.mem)) procs=\(u.procs) threads=\(u.threads) covered=\(f(cov, 2))")
} else {
    let warm = Double(a[1])!, secs = Double(a[2])!; let own = a[3] == "--"
    let p = own ? start(Array(a[4...])) : pid_t(a[3])!
    usleep(UInt32(warm * 1e6)); let b = use(p), t = now(); var peak = b.mem; var front = 0, n = 0
    while now() - t < secs { usleep(500_000); peak = max(peak, use(p).mem); n += 1; if window(p) { front += 1 } }
    let e = use(p), d = now() - t
    print("cpu%=\(f((e.cpu - b.cpu) / d * 100, 2)) mem=\(f(e.mem)) peak=\(f(peak)) wake/s=\(f((e.wake - b.wake) / d)) mW=\(f((e.nj - b.nj) / d / 1e6, 1)) procs=\(e.procs) threads=\(e.threads) window_on_screen=\(front)/\(n) covered=\(f(covered(p), 2))")
    if own { stop(p) }
}
