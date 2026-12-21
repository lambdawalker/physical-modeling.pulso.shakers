// SPDX-License-Identifier: MIT
import AppKit

let fm = FileManager.default
let home = fm.homeDirectoryForCurrentUser
let apps = home.appendingPathComponent("Applications")
let clap = home.appendingPathComponent("Library/Audio/Plug-Ins/CLAP")
let standard = home.appendingPathComponent("Library/Audio/Plug-Ins/VST3")
let payload = Bundle.main.resourceURL!.appendingPathComponent("Payload")
let version = Bundle.main.object(forInfoDictionaryKey: "CFBundleVersion") as! String
let names = ["Semilla-\(version).vst3", "SemillaMulti-\(version).vst3", "Semilla-\(version).clap", "SemillaMulti-\(version).clap", "Semilla.app"]
var removePrevious = CommandLine.arguments.contains("--remove-previous")

func olderBundles(_ folder: URL) -> [URL] {
    let app = apps.appendingPathComponent("Semilla.app")
    guard let old = Bundle(url: app)?.object(forInfoDictionaryKey: "CFBundleVersion") as? String,
          old.range(of: #"^[0-9]+\.[0-9]+\.[0-9]+$"#, options: .regularExpression) != nil,
          old.compare(version, options: .numeric) == .orderedAscending else { return [] }
    let suffix = old.compare("1.3.0", options: .numeric) == .orderedAscending ? "" : "-" + old
    return ["Semilla", "SemillaMulti"].compactMap { base in
        let name = base + suffix
        let file = folder.appendingPathComponent(name + ".vst3")
        guard (try? file.resourceValues(forKeys: [.isSymbolicLinkKey]).isSymbolicLink) == false,
              let bundle = Bundle(url: file), bundle.bundleIdentifier == "music.semilla." + name + ".vst3",
              bundle.object(forInfoDictionaryKey: "CFBundleVersion") as? String == old else { return nil }
        return file
    }
}

func install(_ folder: URL) throws {
    let obsolete = removePrevious ? olderBundles(folder) : []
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
    for file in obsolete { try fm.trashItem(at: file, resultingItemURL: nil) }
}

if let i = CommandLine.arguments.firstIndex(of: "--vst3-dir"), i + 1 < CommandLine.arguments.count {
    try install(URL(fileURLWithPath: CommandLine.arguments[i + 1], isDirectory: true))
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
    let cleanup = NSButton(checkboxWithTitle: "Move the previous VST3 pair to Trash (older projects may need it)", target: nil, action: nil)
    cleanup.state = removePrevious ? .on : .off
    cleanup.sizeToFit()
    if !olderBundles(folder).isEmpty { prompt.accessoryView = cleanup }
    prompt.addButton(withTitle: "Install")
    prompt.addButton(withTitle: "Choose Folder…")
    prompt.addButton(withTitle: "Cancel")
    switch prompt.runModal() {
    case .alertFirstButtonReturn:
        do {
            removePrevious = cleanup.state == .on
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
