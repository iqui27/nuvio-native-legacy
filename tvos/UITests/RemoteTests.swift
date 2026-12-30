import XCTest

final class RemoteTests: XCTestCase {
    @MainActor
    func testSelectionBackMenuAndResume() {
        continueAfterFailure = false
        let app = XCUIApplication()
        let remote = XCUIRemote.shared
        app.launch()

        func expectFocus(_ identifier: String) {
            let button = app.buttons[identifier]
            XCTAssertTrue(button.waitForExistence(timeout: 5), identifier)
            XCTAssertTrue(button.wait(for: \.hasFocus, toEqual: true, timeout: 5), identifier)
        }

        func capture(_ name: String) {
            let attachment = XCTAttachment(screenshot: XCUIScreen.main.screenshot())
            attachment.name = name
            attachment.lifetime = .keepAlways
            add(attachment)
        }

        func focusedItem(_ prefix: String, excluding previous: String = "") -> XCUIElement {
            let match = NSPredicate(format: "identifier BEGINSWITH %@ AND identifier != %@ AND hasFocus == true",
                                    prefix, previous)
            let button = app.buttons.matching(match).firstMatch
            XCTAssertTrue(button.waitForExistence(timeout: 5))
            return button
        }

        func roundTripToHomeScreen() {
            remote.press(.home)
            XCTAssertTrue(app.wait(for: .runningBackground, timeout: 5) || app.state == .runningBackgroundSuspended)
            app.activate()
            XCTAssertTrue(app.wait(for: .runningForeground, timeout: 5))
        }

        expectFocus("hero")
        capture("Home")
        remote.press(.select)
        expectFocus("detail-back")
        XCTAssertTrue(app.staticTexts["The Invite"].waitForExistence(timeout: 5))
        remote.press(.menu)
        expectFocus("hero")
        remote.press(.down)
        expectFocus("card-00")
        remote.press(.left)
        let menu = focusedItem("menu-").identifier
        capture("Menu")
        roundTripToHomeScreen()
        expectFocus(menu)
        remote.press(.menu)
        expectFocus("card-00")
        for identifier in ["01", "02", "03", "04", "05", "06", "15"] {
            remote.press(.right)
            expectFocus("card-\(identifier)")
        }
        roundTripToHomeScreen()
        expectFocus("card-15")
        capture("Fileiras")
        remote.press(.select)
        expectFocus("detail-back")
        XCTAssertTrue(app.staticTexts["3 Body Problem"].waitForExistence(timeout: 5))
        capture("Detalhes")
        roundTripToHomeScreen()
        expectFocus("detail-back")
        remote.press(.menu)
        expectFocus("card-15")
        remote.press(.down)
        let origin = focusedItem("card-", excluding: "card-15").identifier
        XCTAssertFalse(["00", "01", "02", "03", "04", "05", "06", "15"].contains {
            origin == "card-\($0)"
        })
        remote.press(.select)
        expectFocus("detail-back")
        remote.press(.select)
        expectFocus(origin)
    }

    @MainActor
    func testMenuFocusIsIndependentOfSelection() {
        continueAfterFailure = false
        let app = XCUIApplication()
        let remote = XCUIRemote.shared
        app.launch()
        XCTAssertTrue(app.buttons["hero"].wait(for: \.hasFocus, toEqual: true, timeout: 5))
        remote.press(.left)
        let current = app.buttons.matching(NSPredicate(format: "identifier BEGINSWITH 'menu-' AND hasFocus == true"))
        XCTAssertTrue(current.firstMatch.waitForExistence(timeout: 5))
        switch current.firstMatch.identifier {
        case "menu-home": remote.press(.down)
        case "menu-shows": remote.press(.up)
        default: break
        }
        XCTAssertTrue(app.buttons["menu-movies"].wait(for: \.hasFocus, toEqual: true, timeout: 5))
        XCTAssertTrue(app.buttons["menu-home"].isSelected)
        XCTAssertFalse(app.buttons["menu-movies"].isSelected)
        remote.press(.select)
        XCTAssertTrue(app.buttons["hero"].wait(for: \.hasFocus, toEqual: true, timeout: 5))
        XCTAssertTrue(app.buttons["menu-movies"].isSelected)
        remote.press(.down)
        XCTAssertTrue(app.buttons["card-02"].wait(for: \.hasFocus, toEqual: true, timeout: 5))
        XCTAssertFalse(app.buttons["card-00"].exists)
    }
}
