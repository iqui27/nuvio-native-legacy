import SwiftUI

struct Island: ViewModifier {
    @Environment(\.accessibilityReduceTransparency) private var reduceTransparency

    func body(content: Content) -> some View {
        let shape = RoundedRectangle(cornerRadius: CGFloat(NV_R_ISLAND), style: .continuous)
        if reduceTransparency {
            content.background(Color(nuvio: NV_C_GLASS_SOLID), in: shape)
        } else if #available(tvOS 26, *) {
            content.glassEffect(.regular.tint(Color(nuvio: NV_C_GLASS_ISLAND)), in: shape)
        } else {
            content.background(Color(nuvio: NV_C_GLASS_ISLAND), in: shape)
                .background(.ultraThinMaterial, in: shape)
                .overlay(shape.strokeBorder(Color(nuvio: NV_C_GLASS_HIGHLIGHT)))
        }
    }
}

struct TVButtonStyle: ButtonStyle {
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    let focused: Bool
    var border: Color?
    var radius = CGFloat(NV_R_CARD)

    func makeBody(configuration: Configuration) -> some View {
        let shape = RoundedRectangle(cornerRadius: radius, style: .continuous)
        configuration.label
            .overlay {
                if let border {
                    shape.stroke(NuvioTokens.dark, lineWidth: NuvioTokens.ring * 2)
                        .overlay(shape.stroke(border, lineWidth: NuvioTokens.ring))
                        .opacity(focused ? 1 : 0)
                        .animation(NuvioTokens.fade, value: focused)
                }
            }
            .scaleEffect(reduceMotion ? 1 : configuration.isPressed ? 0.97 : focused ? NuvioTokens.scale : 1)
            .animation(reduceMotion ? nil : NuvioTokens.focus, value: focused)
            .animation(reduceMotion ? nil : NuvioTokens.fade, value: configuration.isPressed)
    }
}

struct TVAction: View {
    @Environment(\.accessibilityReduceTransparency) private var reduceTransparency
    let title: String
    let symbol: String
    let focused: Bool
    let palette: NuvioPalette
    let action: () -> Void

    var body: some View {
        let idle = reduceTransparency ? NV_C_SOLID_CHIP : NV_C_GLASS_CHIP
        Button(action: action) {
            Label(title, systemImage: symbol)
                .font(NuvioTokens.label)
                .padding(.horizontal, CGFloat(NV_SP_FLOW00_INSET))
                .frame(height: TVHomeLayout.controlHeight)
                .foregroundStyle(focused ? Color(nuvio: palette.ink) : NuvioTokens.text)
                .background(Color(nuvio: focused ? palette.accent : idle), in: Capsule())
        }
        .buttonStyle(TVButtonStyle(focused: focused))
    }
}

struct Artwork: View {
    let path: String

    var body: some View {
        GeometryReader { frame in
            if let image = UIImage(named: "Art/\(path)") {
                Image(uiImage: image)
                    .resizable()
                    .scaledToFill()
                    .frame(width: frame.size.width, height: frame.size.height)
                    .clipped()
            } else {
                Color(nuvio: NV_C_GLASS_SOLID)
                    .overlay(Image(systemName: "photo").font(NuvioTokens.hero))
            }
        }
        .accessibilityHidden(true)
    }
}

struct Stage: View {
    let title: MediaTitle
    let dimmed: Bool

    var body: some View {
        Artwork(path: title.backdrop)
            .overlay {
                LinearGradient(
                    colors: [NuvioTokens.background, NuvioTokens.background.opacity(0.77), .clear],
                    startPoint: .leading, endPoint: UnitPoint(x: 0.76, y: 0.5)
                )
            }
            .overlay {
                LinearGradient(stops: [
                    .init(color: NuvioTokens.background.opacity(0.3), location: 0),
                    .init(color: .clear, location: 0.32),
                    .init(color: NuvioTokens.background.opacity(0.55), location: 0.74),
                    .init(color: NuvioTokens.background, location: 1)
                ], startPoint: .top, endPoint: .bottom)
            }
            .overlay(NuvioTokens.background.opacity(dimmed ? 0.62 : 0))
            .animation(NuvioTokens.fade, value: dimmed)
            .ignoresSafeArea()
    }
}

struct TitleCard: View {
    let title: MediaTitle
    let palette: NuvioPalette
    let size: CGSize
    let focused: Bool
    let action: () -> Void

    var body: some View {
        let wide = title.progress != nil
        let radius = CGFloat(wide ? NV_R_CARD : NV_R_TILE)
        Button(action: action) {
            Artwork(path: wide ? title.backdrop : title.poster)
                .frame(width: size.width, height: size.height)
                .overlay(alignment: .bottomLeading) {
                    if let progress = title.progress {
                        VStack(alignment: .leading, spacing: NuvioTokens.buttons) {
                            Text(title.name).font(NuvioTokens.label).lineLimit(1)
                            GeometryReader { track in
                                Capsule().fill(NuvioTokens.text.opacity(0.35))
                                    .overlay(alignment: .leading) {
                                        Capsule().fill(Color(nuvio: palette.accent))
                                            .frame(width: track.size.width * progress)
                                    }
                            }
                            .frame(height: 5)
                        }
                        .padding(NuvioTokens.items)
                        .padding(.top, NuvioTokens.blocks)
                        .background(LinearGradient(colors: [.clear, NuvioTokens.dark.opacity(0.96)],
                                                   startPoint: .top, endPoint: .bottom))
                    }
                }
                .clipShape(RoundedRectangle(cornerRadius: radius, style: .continuous))
        }
        .buttonStyle(TVButtonStyle(focused: focused, border: Color(nuvio: palette.accent), radius: radius))
        .accessibilityLabel(Text(title.name))
        .accessibilityIdentifier("card-\(title.id)")
    }
}
