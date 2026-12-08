"""Jellyfin AIO extensions over the same loopback HTTP harness as stock Jellyfin."""
OWNER = "1" * 32
CHILD = "2" * 32
ITEM = "a" * 32
SERVER = "beadface" + "0" * 24
OWNER_TOKEN = "aio-fixture-owner"
CHILD_TOKEN = "aio-fixture-child"


def sources():
    return [dict(Id=ITEM if i == 0 else "version-%d" % i, SupportsDirectPlay=True,
                 Container="mp4", Protocol="File" if i == 1 else "Http",
                 Path={1: "/mnt/private/movie#1?.mkv",
                       2: "https://cdn.example/video.mp4?ApiKey=private&signature=valid&%61pi_key=private"}.get(i),
                 aiostreams={"id": "stable-first" if i == 0 else "release-%d" % i,
                             "name": "Version One" if i == 0 else "Other version",
                             "description": "Release notes", "bingeGroup": "fixture|1080p"})
            for i in range(10)]


def user(uid, name, needs=None, hidden=False, avatar=None):
    return {"user": {"Id": uid, "Name": name}, "avatar": avatar, "hidden": hidden, "needs": needs}


def dispatch(h, method, p, q):
    if p == "/cdn/redirected.mp4" and method == "HEAD":
        good = q == {"sig": ["ok"]} and not h.headers.get("Authorization") and not h.headers.get("X-Emby-Token")
        return h.reply(200 if good else 400)
    if p in ("/aio/System/Info/Public", "/aio/plain/System/Info/Public", "/aio/emby/System/Info/Public"):
        if h.headers.get("X-Emby-Token") or 'Token=' in h.headers.get("Authorization", ""):
            return h.reply(400)
        body = {"Id": SERVER, "Version": "12.0.0", "ServerName": "AIOStreams"}
        if p != "/aio/plain/System/Info/Public":
            body["aiostreams"] = {
                "logo": "https://art.example/logo.png?size=2", "configureUrl": "https://user@art.example/setup",
                "pinSignIn": True, "personal": False, "version": {"tag": "v2.35", "channel": "stable", "commit": "abc123"},
                "features": {"versions": 1, "refreshVersions": 1, "users": 1, "playedUpTo": 1,
                             "fillers": 1, "dropped": 1, "genreRequired": 1, "reports": 2, "history": True},
            }
        return h.reply(200, body)
    if p.startswith("/aio/plain/"):
        raise AssertionError("An unadvertised extension reached the server")
    p = p.removeprefix("/aio")
    if p.startswith("/emby/"):
        p = p.removeprefix("/emby")
        token = h.headers.get("X-Emby-Token")
    else:
        _, token = h.auth()
    uid = {OWNER_TOKEN: OWNER, CHILD_TOKEN: CHILD}.get(token)
    if p == f"/Videos/{ITEM}/stream" and method == "HEAD":
        if q.get("ApiKey") not in ([OWNER_TOKEN], [CHILD_TOKEN]) or q.get("MediaSourceId") != [ITEM]:
            return h.reply(401)
        path = "/cdn/redirected.mp4?sig=ok"
        if q.get("PlaySessionId") == ["leaky"]:
            path += "&api_key=" + CHILD_TOKEN
        h.send_response(302)
        h.send_header("Location", f"http://127.0.0.1:{h.server.cdn_port}{path}")
        h.send_header("Content-Length", "0")
        h.end_headers()
        return
    if not uid:
        return h.reply(401)
    if p in ("/UserViews", f"/Users/{uid}/Views"):
        return h.reply(200, {"Items": [{"Id": "f00d", "Name": "Catalog", "CollectionType": "mixed",
                                         "aiostreams": {"genreRequired": True}}]})
    if p == "/Genres" and method == "GET" and q == {"ParentId": ["f00d"], "UserId": [uid]}:
        return h.reply(200, {"Items": [{"Id": "a1", "Name": "None"}, {"Id": "a2", "Name": "Sci-Fi & Fantasy"}]})
    if p == "/Items":
        rows = []
        if q.get("Genres") == ["Sci-Fi & Fantasy"] and q.get("SearchTerm") == ["Space Opera"]:
            assert q.get("IncludeItemTypes") == ["Movie,Series,BoxSet"]
            rows = [{"Id": "f001", "Name": "Space Opera Collection", "Type": "BoxSet"}]
        return h.reply(200, {"Items": rows, "TotalRecordCount": len(rows)})
    if p == f"/Shows/{ITEM}/Episodes":
        return h.reply(200, {"TotalRecordCount": 2, "Items": [
            {"Id": "e1", "ParentIndexNumber": 1, "IndexNumber": 1, "aiostreams": {"filler": True}},
            {"Id": "e2", "ParentIndexNumber": 1, "IndexNumber": 2, "aiostreams": {"filler": "true", "recap": True},
             "UserData": {"Played": False, "IsFavorite": True, "Likes": None}},
        ]})
    if p == f"/Items/{ITEM}" and method == "GET":
        return h.reply(200, {"Id": ITEM, "Type": "Series", "Name": "Fixture Show",
                             "UserData": {"Played": True, "IsFavorite": False,
                                          "Likes": h.server.fixture_likes, "Rating": 8.5}})
    if p == "/Items/bbbb" and method == "GET":
        return h.reply(200, {"Id": "bbbb", "Type": "Episode"})
    if p == f"/Items/{ITEM}/PlaybackInfo" and method == "POST":
        b = h.body()
        assert b["UserId"] == uid
        rows, sid = sources(), "listed"
        if "MediaSourceId" in b:
            assert not {"Fresh", "Refresh"}.intersection(b)
            rows = [s for s in rows if s["Id"] == b["MediaSourceId"]]
            sid = "leaky" if uid == CHILD else "selected"
        elif b.get("Refresh"):
            assert b["AllVersions"] is True
        else:
            assert b["Fresh"] is True
        return h.reply(200, {"PlaySessionId": sid, "MediaSources": rows})
    if p == "/AIOStreams/Users" and method == "GET":
        if uid == CHILD:
            return h.reply(200, [user(OWNER, "Owner"), user(CHILD, "Child", "pin", True)])
        return h.reply(200, [user(OWNER, "Owner"), user(CHILD, "Child", "pin", avatar="file:///private/avatar"),
                             user("a" * 32, "Hidden", None, True), user("b" * 32, "Pass", "password"),
                             user("c" * 32, "Both", "password-pin"), user("d" * 32, "Unknown", "unsupported")])
    if p == "/AIOStreams/Token" and method == "POST":
        b = h.body()
        assert set(b) == {"UserId", "Pw"} and token == OWNER_TOKEN
        if b["UserId"] != CHILD:
            return h.reply(404)
        secret = b["Pw"]
        if secret == "rate":
            h.send_response(429)
            h.send_header("Retry-After", "17")
            h.send_header("Content-Length", "0")
            h.end_headers()
            return
        if secret not in ("1234", "reuse", "mismatch"):
            return h.reply(401)
        return h.reply(200, {"User": {"Id": OWNER if secret == "mismatch" else CHILD, "Name": "Child"},
                             "AccessToken": OWNER_TOKEN if secret == "reuse" else CHILD_TOKEN, "ServerId": SERVER})
    if p == "/AIOStreams/PlayedUpTo/e1" and method == "POST":
        assert not q and uid == OWNER
        return h.reply(204)
    if p == "/Sessions/Playing" and method == "POST":
        b = h.body()
        assert b["ItemId"] == ITEM and b["MediaSourceId"] == ITEM and b["PlaySessionId"] == "selected"
        return h.reply(204)
    if p == f"/UserItems/{ITEM}/Rating" and method == "POST":
        assert q in ({"userId": [uid], "Likes": ["true"]}, {"userId": [uid], "Likes": ["false"]}) and h.body() == {}
        h.server.fixture_likes = q["Likes"] == ["true"]
        return h.reply(200, {"Likes": h.server.fixture_likes, "Rating": 8.5})
    return h.reply(404)
