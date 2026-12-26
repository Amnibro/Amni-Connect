package com.amni.connect;
import org.junit.Test;
import static org.junit.Assert.*;
public class ConnectCoreTest {
    @Test public void classifyAndCleartext() {
        assertEquals(ConnectCore.CLASS_LAN, ConnectCore.classifyHost("192.168.1.42"));
        assertEquals(ConnectCore.CLASS_LAN, ConnectCore.classifyHost("my-pc.local"));
        assertEquals(ConnectCore.CLASS_TAILSCALE, ConnectCore.classifyHost("100.77.1.5"));
        assertEquals(ConnectCore.CLASS_TAILSCALE, ConnectCore.classifyHost("antman-pc.tailnet.ts.net"));
        assertEquals(ConnectCore.CLASS_QUICK_TUNNEL, ConnectCore.classifyHost("https://fast-fox.trycloudflare.com"));
        assertEquals(ConnectCore.CLASS_PUBLIC, ConnectCore.classifyHost("https://rd.example.com"));
        assertTrue(ConnectCore.isCleartextAllowed("http://192.168.1.42:3389"));
        assertTrue(ConnectCore.isCleartextAllowed("http://100.77.1.5:3389"));
        assertFalse(ConnectCore.isCleartextAllowed("http://rd.example.com"));
        assertFalse(ConnectCore.isCleartextAllowed("http://fast-fox.trycloudflare.com"));
    }
    @Test public void parseAndBuildUrls() {
        ConnectCore.ParsedPair p1 = ConnectCore.parsePairUrl("amni-connect://pair?origin=https%3A%2F%2Frd.example.com&code=home%20pc&name=Office");
        assertTrue(p1.valid());
        assertEquals("https://rd.example.com", p1.origin);
        assertEquals("HOME-PC", p1.code);
        assertEquals("Office", p1.name);
        assertEquals(ConnectCore.CLASS_PUBLIC, p1.hostClass);
        ConnectCore.ParsedPair p2 = ConnectCore.parsePairUrl("100.77.1.5");
        assertEquals("http://100.77.1.5:3389", p2.origin);
        assertEquals(ConnectCore.CLASS_TAILSCALE, p2.hostClass);
        assertEquals("HOME-PC", ConnectCore.sanitizeCode("  home pc!! "));
        assertTrue(ConnectCore.roomCodeOk("ABCD"));
        assertFalse(ConnectCore.roomCodeOk("ABC"));
        assertTrue(ConnectCore.roomCodeStrong("LONG-CODE-99"));
        String viewer = ConnectCore.buildViewerUrl("https://rd.example.com", "home pc", "");
        assertTrue(viewer.startsWith("https://rd.example.com/viewer?host=rd.example.com&code=HOME-PC"));
        String uri = ConnectCore.buildPairUri("http://192.168.1.10:3389", "TEST1", "Desk");
        assertTrue(uri.startsWith("amni-connect://pair?origin="));
    }
    @Test public void hostStoreRoundTrip() {
        String s = "";
        s = ConnectCore.upsertHost(s, "Home PC", "http://192.168.1.10:3389", "HOME1", "lan");
        s = ConnectCore.upsertHost(s, "Office", "https://rd.example.com", "OFFC2", "remote");
        s = ConnectCore.upsertHost(s, "Home Renamed", "http://192.168.1.10:3389", "HOME2", "lan");
        String[] rows = s.split("\n");
        assertEquals(2, rows.length);
        assertTrue(rows[0].startsWith("http://192.168.1.10:3389\tHOME2\tHome Renamed\tlan"));
        String rem = ConnectCore.removeHost(s, "https://rd.example.com");
        assertEquals(1, rem.split("\n").length);
        assertEquals(3, ConnectCore.pickMode(1, 1, 1, 1));
        assertEquals(2, ConnectCore.pickMode(1, 1, 0, 1));
        assertEquals(4, ConnectCore.pickMode(1, 0, 0, 1));
        assertEquals(1, ConnectCore.pickMode(1, 0, 0, 0));
    }
}
