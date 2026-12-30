sub Main()
    port = CreateObject("roMessagePort")
    screen = CreateObject("roSGScreen")
    screen.setMessagePort(port)
    scene = screen.createScene("NuvioScene")
    scene.observeField("exitRequested", port)
    screen.show()
    while true
        message = wait(0, port)
        if type(message) = "roSGScreenEvent"
            if message.isScreenClosed() then return
        else if type(message) = "roSGNodeEvent"
            if message.getField() = "exitRequested" then return
        end if
    end while
end sub
