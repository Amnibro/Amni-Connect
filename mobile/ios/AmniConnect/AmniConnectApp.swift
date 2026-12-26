import SwiftUI
@main struct AmniConnectApp: App {
    @State private var incomingUrl: URL? = nil
    var body: some Scene {
        WindowGroup {
            ContentView(incomingUrl: $incomingUrl)
                .preferredColorScheme(.dark)
                .onOpenURL { incomingUrl = $0 }
        }
    }
}
