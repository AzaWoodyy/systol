import CoreAudio
// Prints the processes that are sending sound right now.
var a = AudioObjectPropertyAddress(mSelector: kAudioHardwarePropertyProcessObjectList, mScope: kAudioObjectPropertyScopeGlobal, mElement: 0)
var n: UInt32 = 0; let sys = AudioObjectID(kAudioObjectSystemObject)
AudioObjectGetPropertyDataSize(sys, &a, 0, nil, &n)
var ids = [AudioObjectID](repeating: 0, count: Int(n)/4); AudioObjectGetPropertyData(sys, &a, 0, nil, &n, &ids)
func get(_ o: AudioObjectID, _ s: AudioObjectPropertySelector) -> Int32 { var p = AudioObjectPropertyAddress(mSelector: s, mScope: kAudioObjectPropertyScopeGlobal, mElement: 0); var v: Int32 = 0; var z: UInt32 = 4; AudioObjectGetPropertyData(o, &p, 0, nil, &z, &v); return v }
for i in ids where get(i, kAudioProcessPropertyIsRunningOutput) == 1 { let pid = get(i, kAudioProcessPropertyPID); var b = [CChar](repeating: 0, count: 4096); proc_pidpath(pid, &b, 4096); print(pid, String(String(cString: b).split(separator: "/").last ?? "?")) }
