// SPDX-License-Identifier: MIT
import AppKit

let fm = FileManager.default
let home = fm.homeDirectoryForCurrentUser
let apps = home.appendingPathComponent("Applications")
let clap = home.appendingPathComponent("Library/Audio/Plug-Ins/CLAP")
let standard = home.appendingPathComponent("Library/Audio/Plug-Ins/VST3")
let payload = Bundle.main.resourceURL!.appendingPathComponent("Payload")
let version = Bundle.main.infoDictionary!["CFBundleVersion"] as! String
let names = ["Semilla.vst3", "SemillaMulti.vst3", "Semilla-" + version + ".clap", "SemillaMulti-" + version + ".clap", "Semilla.app"]

func install(_ folder: URL) throws {
    let paths = names.map { ($0, ($0 == "Semilla.app" ? apps : ($0.hasSuffix(".clap") ? clap : folder)).appendingPathComponent($0)) }
    for (name, dest) in paths {
        let source = payload.appendingPathComponent(name)
        guard let id = Bundle(url: source)?.bundleIdentifier,
              !fm.fileExists(atPath: dest.path) || Bundle(url: dest)?.bundleIdentifier == id else {
            throw NSError(domain: "Semilla", code: 1, userInfo: [
                NSLocalizedDescriptionKey: "Cannot replace an unrelated item at " + dest.path])
        }
    }
    for (name, dest) in paths {
        let parent = dest.deletingLastPathComponent()
        try fm.createDirectory(at: parent, withIntermediateDirectories: true)
        let stage = parent.appendingPathComponent(".semilla-" + UUID().uuidString)
        defer { try? fm.removeItem(at: stage) }
        try fm.copyItem(at: payload.appendingPathComponent(name), to: stage)
        if fm.fileExists(atPath: dest.path) {
            _ = try fm.replaceItemAt(dest, withItemAt: stage, options: .usingNewMetadataOnly)
        } else {
            try fm.moveItem(at: stage, to: dest)
        }
    }
}

if CommandLine.arguments.count == 3 && CommandLine.arguments[1] == "--vst3-dir" {
    try install(URL(fileURLWithPath: CommandLine.arguments[2], isDirectory: true))
    exit(0)
}

let app = NSApplication.shared
app.setActivationPolicy(.regular)
app.activate(ignoringOtherApps: true)
var folder = standard
while true {
    let prompt = NSAlert()
    prompt.messageText = "Where should Semilla install the VST3 plug-ins?"
    prompt.informativeText = "Choose a folder your DAW scans for Semilla and Semilla Multi.\n\n" +
        folder.path + "\n\nCLAP plug-ins go in ~/Library/Audio/Plug-Ins/CLAP. The standalone app goes in ~/Applications."
    prompt.addButton(withTitle: "Install")
    prompt.addButton(withTitle: "Choose Folder…")
    prompt.addButton(withTitle: "Cancel")
    switch prompt.runModal() {
    case .alertFirstButtonReturn:
        do {
            try install(folder)
            let done = NSAlert()
            done.messageText = "Semilla is installed"
            done.informativeText = "Rescan your plug-ins in your DAW.\n\n" + folder.path
            done.runModal()
            exit(0)
        } catch {
            NSAlert(error: error).runModal()
        }
    case .alertSecondButtonReturn:
        let panel = NSOpenPanel()
        panel.canChooseDirectories = true
        panel.canChooseFiles = false
        panel.canCreateDirectories = true
        panel.prompt = "Use Folder"
        panel.directoryURL = folder
        if panel.runModal() == .OK, let url = panel.url { folder = url }
    default: exit(0)
    }
}
