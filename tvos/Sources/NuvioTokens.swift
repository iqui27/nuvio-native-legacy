import Foundation

struct TVHomeLayout {
    static let clockHeight: CGFloat = 56
    static let controlHeight: CGFloat = 60
    static let expandedRowWidth: CGFloat = 288
    static let cardInset = CGFloat(NV_SP_ITEMS)

    let featureHeight: CGFloat
    let landscape: CGSize
    let poster: CGSize

    init(height: CGFloat) {
        featureHeight = height * 0.82
        let wideHeight = min(236, height * 0.27)
        let posterHeight = min(318, height * 0.36)
        landscape = CGSize(width: wideHeight * 16 / 9, height: wideHeight)
        poster = CGSize(width: posterHeight * 2 / 3, height: posterHeight)
    }
}

struct NuvioPalette {
    let accent: UInt32
    let ink: UInt32

    init(id: MediaTitle.ID, preference: String) {
        let theme = UInt32(preference).map { $0 | 255 }
        let candidate = theme ?? (id == "08" ? NV_C_CTA_INVITE : NV_C_ACCENT)
        let darkContrast = Self.contrast(candidate, NV_C_GLASS_BG)
        let lightContrast = Self.contrast(candidate, NV_C_TEXT_PRIMARY)
        accent = darkContrast >= 3 && max(darkContrast, lightContrast) >= 4.5 ? candidate : NV_C_ACCENT
        ink = Self.contrast(accent, NV_C_GLASS_BG) >= 4.5 ? NV_C_GLASS_BG : NV_C_TEXT_PRIMARY
    }

    static func contrast(_ first: UInt32, _ second: UInt32) -> Double {
        func luminance(_ rgba: UInt32) -> Double {
            func channel(_ shift: Int) -> Double {
                let value = Double((rgba >> shift) & 255) / 255
                return value <= 0.04045 ? value / 12.92 : pow((value + 0.055) / 1.055, 2.4)
            }
            return 0.2126 * channel(24) + 0.7152 * channel(16) + 0.0722 * channel(8)
        }
        let left = luminance(first)
        let right = luminance(second)
        return (max(left, right) + 0.05) / (min(left, right) + 0.05)
    }
}

#if os(tvOS)
import SwiftUI

extension Color {
    init(nuvio rgba: UInt32) {
        self.init(
            .sRGB, red: Double(rgba >> 24) / 255, green: Double((rgba >> 16) & 255) / 255,
            blue: Double((rgba >> 8) & 255) / 255, opacity: Double(rgba & 255) / 255
        )
    }
}

enum NuvioTokens {
    static let safe = CGFloat(NV_SP_TV_SAFE)
    static let small = CGFloat(NV_SP_IN_BADGE)
    static let buttons = CGFloat(NV_SP_BUTTONS)
    static let items = CGFloat(NV_SP_ITEMS)
    static let blocks = CGFloat(NV_SP_BLOCKS)
    static let columns = CGFloat(NV_SP_COLUMNS)
    static let ring = CGFloat(NV_FOCUS_RING_W)
    static let scale = CGFloat(NV_FOCUS_SCALE)
    static let fade = Animation.easeOut(duration: Double(NV_MOTION_FADE_REDUCED_MS) / 1000)
    static let focus = Animation.interpolatingSpring(
        stiffness: pow(Double(NV_MOTION_FOCUS_K), 2), damping: 1.6 * Double(NV_MOTION_FOCUS_K)
    )
    static let glide = Animation.interpolatingSpring(
        stiffness: pow(Double(NV_MOTION_GLIDE_W), 2), damping: 2 * Double(NV_MOTION_GLIDE_W)
    )
    static let background = Color(nuvio: NV_C_BG)
    static let dark = Color(nuvio: NV_C_GLASS_BG)
    static let text = Color(nuvio: NV_C_TEXT_PRIMARY)
    static let secondary = Color(nuvio: NV_C_TEXT_SECONDARY)
    static let hero = inter(NV_TXT_HERO_SIZE, NV_TXT_HERO_WEIGHT)
    static let section = inter(NV_TXT_SECTION_SIZE, NV_TXT_SECTION_WEIGHT)
    static let label = inter(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT)
    static let body = inter(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT)
    static let caption = inter(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT)

    private static func inter(_ size: Int32, _ weight: Int32) -> Font {
        let face = [400: "Regular", 500: "Medium", 600: "SemiBold", 700: "Bold"][Int(weight)] ?? "Regular"
        return .custom("\(NV_FONT_UI)-\(face)", fixedSize: CGFloat(max(size, NV_TXT_MIN_SIZE)))
    }
}
#endif
