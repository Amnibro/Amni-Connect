#![cfg_attr(windows, windows_subsystem = "windows")]
mod wire;
#[cfg(windows)]
mod capture;
mod ptr;

use enigo::{Axis, Button, Coordinate, Direction, Enigo, InputError, Key, Keyboard, Mouse, Settings};
use serde::{Deserialize, Serialize};
use std::sync::{Arc, Mutex, MutexGuard, TryLockError};
use std::time::{Duration, Instant};
use tokio::io::{AsyncBufReadExt, AsyncWriteExt, BufReader};
use tokio::net::TcpListener;
const ERR_LIMIT: u32 = 5;
const REBUILD_LIMIT: u32 = 3;
const LAND_TOL: i32 = 4;
const MISS_DIRECT: u32 = 3;
const MISS_FATAL: u32 = 8;
const SETTLE_MS: u64 = 60;
const STALE_MS: u64 = 400;
const V_EARLY: i8 = -1;
const V_STALE: i8 = 0;
const V_LAND: i8 = 1;
const V_MISS: i8 = 2;
const STUCK_TICKS: u32 = 5;
#[derive(Serialize, Deserialize, Debug)]
struct InputEvent {
    #[serde(rename = "type")]
    event_type: String,
    x: Option<f64>,
    y: Option<f64>,
    dx: Option<f64>,
    dy: Option<f64>,
    key: Option<String>,
    code: Option<String>,
    room_id: Option<String>,
}
#[cfg(windows)]
fn make_dpi_aware() -> bool {
    use windows::Win32::UI::HiDpi::{SetProcessDpiAwarenessContext, DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2, DPI_AWARENESS_CONTEXT_SYSTEM_AWARE};
    unsafe {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2).is_ok()
            || SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE).is_ok()
    }
}
#[cfg(not(windows))]
fn make_dpi_aware() -> bool {
    true
}
#[cfg(windows)]
fn is_elevated() -> bool {
    use windows::Win32::Security::{GetTokenInformation, TokenElevation, TOKEN_ELEVATION, TOKEN_QUERY};
    use windows::Win32::System::Threading::{GetCurrentProcess, OpenProcessToken};
    use windows::Win32::Foundation::HANDLE;
    unsafe {
        let mut tok = HANDLE::default();
        if OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &mut tok).is_err() {
            return false;
        }
        let mut el = TOKEN_ELEVATION::default();
        let mut len = 0u32;
        let ok = GetTokenInformation(tok, TokenElevation, Some(&mut el as *mut _ as *mut _), std::mem::size_of::<TOKEN_ELEVATION>() as u32, &mut len).is_ok();
        let _ = windows::Win32::Foundation::CloseHandle(tok);
        ok && el.TokenIsElevated != 0
    }
}
#[cfg(not(windows))]
fn is_elevated() -> bool {
    true
}
#[cfg(windows)]
fn set_cursor(x: i32, y: i32) -> bool {
    unsafe { windows::Win32::UI::WindowsAndMessaging::SetCursorPos(x, y) }.is_ok()
}
#[cfg(not(windows))]
fn set_cursor(_x: i32, _y: i32) -> bool {
    false
}
fn shift_base(c: char) -> Option<char> {
    match c {
        'A'..='Z' => Some(c.to_ascii_lowercase()),
        '!' => Some('1'),
        '@' => Some('2'),
        '#' => Some('3'),
        '$' => Some('4'),
        '%' => Some('5'),
        '^' => Some('6'),
        '&' => Some('7'),
        '*' => Some('8'),
        '(' => Some('9'),
        ')' => Some('0'),
        '_' => Some('-'),
        '+' => Some('='),
        '{' => Some('['),
        '}' => Some(']'),
        '|' => Some('\\'),
        ':' => Some(';'),
        '"' => Some('\''),
        '<' => Some(','),
        '>' => Some('.'),
        '?' => Some('/'),
        '~' => Some('`'),
        _ => None,
    }
}
fn wants_shift(s: &str) -> bool {
    s.chars().count() == 1 && s.chars().next().and_then(shift_base).is_some()
}
fn key_from_str(s: &str) -> Option<Key> {
    match s {
        "Enter" => Some(Key::Return),
        "Backspace" => Some(Key::Backspace),
        "Tab" => Some(Key::Tab),
        "Escape" => Some(Key::Escape),
        "Delete" => Some(Key::Delete),
        "ArrowUp" => Some(Key::UpArrow),
        "ArrowDown" => Some(Key::DownArrow),
        "ArrowLeft" => Some(Key::LeftArrow),
        "ArrowRight" => Some(Key::RightArrow),
        "Home" => Some(Key::Home),
        "End" => Some(Key::End),
        "PageUp" => Some(Key::PageUp),
        "PageDown" => Some(Key::PageDown),
        "Control" | "Ctrl" => Some(Key::Control),
        "Shift" => Some(Key::Shift),
        "Alt" => Some(Key::Alt),
        "Meta" | "Win" | "Cmd" | "Super" => Some(Key::Meta),
        " " | "Space" => Some(Key::Unicode(' ')),
        "CapsLock" => Some(Key::CapsLock),
        #[cfg(not(target_os = "macos"))]
        "Insert" => Some(Key::Insert),
        "F1" => Some(Key::F1),
        "F2" => Some(Key::F2),
        "F3" => Some(Key::F3),
        "F4" => Some(Key::F4),
        "F5" => Some(Key::F5),
        "F6" => Some(Key::F6),
        "F7" => Some(Key::F7),
        "F8" => Some(Key::F8),
        "F9" => Some(Key::F9),
        "F10" => Some(Key::F10),
        "F11" => Some(Key::F11),
        "F12" => Some(Key::F12),
        s if s.chars().count() == 1 => s.chars().next().map(|c| Key::Unicode(shift_base(c).unwrap_or(c))),
        s if s.starts_with("Key") && s.len() == 4 => s.chars().nth(3).map(|c| Key::Unicode(c.to_ascii_lowercase())),
        s if s.starts_with("Digit") && s.len() == 6 => s.chars().nth(5).map(Key::Unicode),
        _ => None,
    }
}
struct Ctl {
    eng: Enigo,
    sw: i32,
    sh: i32,
    errs: u32,
    rebuilds: u32,
    misses: u32,
    direct: bool,
    last: String,
    pending: Option<(i32, i32, Instant)>,
    shift_held: bool,
    auto_shift: bool,
    ui: ptr::Ptr,
}
#[cfg(target_os = "macos")]
unsafe impl Send for Ctl {}
impl Ctl {
    fn new() -> Result<Self, Box<dyn std::error::Error>> {
        let eng = Enigo::new(&Settings::default())?;
        let (sw, sh) = eng.main_display().unwrap_or((1920, 1080));
        Ok(Self { eng, sw, sh, errs: 0, rebuilds: 0, misses: 0, direct: false, last: String::new(), pending: None, shift_held: false, auto_shift: false, ui: ptr::Ptr::new(sw, sh) })
    }
    fn shift(&mut self, down: bool, what: &str) {
        let r = self.eng.key(Key::Shift, if down { Direction::Press } else { Direction::Release });
        self.note(what, r);
    }
    fn note(&mut self, what: &str, r: Result<(), InputError>) {
        match r {
            Ok(()) => self.errs = 0,
            Err(e) => {
                let os = std::io::Error::last_os_error();
                self.errs += 1;
                self.last = format!("{what} {e:?} os={:?}", os.raw_os_error());
                eprintln!("[amni-control] ERR #{} {}", self.errs, self.last);
            }
        }
    }
    fn verify(&mut self) {
        let Some((tx, ty, t)) = self.pending else { return };
        let age = t.elapsed().as_millis() as u64;
        if land_verdict(age, 0, 0) == V_EARLY {
            return;
        }
        self.pending = None;
        let Ok((cx, cy)) = self.eng.location() else { return };
        match land_verdict(age, cx - tx, cy - ty) {
            V_LAND => {
                self.misses = 0;
                self.last.starts_with("move did not land").then(|| self.last.clear());
                return;
            }
            V_MISS => {}
            _ => return,
        }
        self.misses += 1;
        self.last = format!("move did not land target={tx},{ty} cursor={cx},{cy} misses={}", self.misses);
        eprintln!("[amni-control] {}", self.last);
        if self.misses >= MISS_FATAL {
            eprintln!("[amni-control] input not landing after {} misses (direct={}) - exiting for host respawn", self.misses, self.direct);
            std::process::exit(3);
        }
        if self.misses >= MISS_DIRECT && !self.direct {
            self.direct = true;
            eprintln!("[amni-control] switching mouse moves to direct SetCursorPos");
        }
    }
    fn move_to(&mut self, tx: i32, ty: i32) {
        if self.ui.abs(tx, ty, self.sw, self.sh) { return self.note("move-uinput", Ok(())); }
        self.verify();
        match self.direct {
            true => {
                let ok = set_cursor(tx, ty);
                self.note("set-cursor", ok.then_some(()).ok_or(InputError::Simulate("SetCursorPos failed")));
            }
            false => {
                let r = self.eng.move_mouse(tx, ty, Coordinate::Abs);
                self.note("move-abs", r);
            }
        }
        self.pending = Some((tx, ty, Instant::now()));
    }
    fn heal(&mut self) {
        if self.errs < ERR_LIMIT {
            return;
        }
        self.rebuilds += 1;
        if self.rebuilds > REBUILD_LIMIT {
            eprintln!("[amni-control] unrecoverable after {REBUILD_LIMIT} rebuilds ({}) - exiting for host respawn", self.last);
            std::process::exit(2);
        }
        match Enigo::new(&Settings::default()) {
            Ok(e) => {
                self.eng = e;
                let (sw, sh) = self.eng.main_display().unwrap_or((self.sw, self.sh));
                self.sw = sw;
                self.sh = sh;
                self.errs = 0;
                eprintln!("[amni-control] rebuilt enigo #{} display {sw}x{sh}", self.rebuilds);
            }
            Err(e) => {
                eprintln!("[amni-control] enigo rebuild failed {e:?} - exiting for host respawn");
                std::process::exit(2);
            }
        }
    }
    fn status(&self) -> String {
        format!(
            "{{\"type\":\"pong\",\"errs\":{},\"rebuilds\":{},\"misses\":{},\"direct\":{},\"elevated\":{},\"display\":[{},{}],\"last\":{}}}\n",
            self.errs,
            self.rebuilds,
            self.misses,
            self.direct,
            is_elevated(),
            self.sw,
            self.sh,
            serde_json::to_string(&self.last).unwrap_or_else(|_| String::from("\"\""))
        )
    }
}
#[cfg(windows)]
fn caps_on() -> bool {
    unsafe { windows::Win32::UI::Input::KeyboardAndMouse::GetKeyState(0x14) as u16 & 1 == 1 }
}
fn lock_ctl(m: &Arc<Mutex<Ctl>>) -> MutexGuard<'_, Ctl> {
    m.lock().unwrap_or_else(|e| e.into_inner())
}
fn apply(c: &mut Ctl, ev: &InputEvent) -> Option<String> {
    if ev.event_type == "ping" {
        return Some(c.status());
    }
    if ev.event_type == "mouse-move" || ev.event_type == "mouse-move-rel" {
        if let Ok((sw, sh)) = c.eng.main_display() {
            if sw > 0 && sh > 0 {
                c.sw = sw;
                c.sh = sh;
            }
        }
    }
    let (sw, sh) = (c.sw as f64, c.sh as f64);
    match ev.event_type.as_str() {
        "reset-mods" => {
            if c.shift_held || c.auto_shift {
                c.shift(false, "reset-shift");
                c.shift_held = false;
                c.auto_shift = false;
            }
            for k in [Key::Control, Key::Alt, Key::Meta] {
                let _ = c.eng.key(k, Direction::Release);
            }
            #[cfg(windows)]
            if caps_on() {
                let r = c.eng.key(Key::CapsLock, Direction::Click);
                c.note("caps-clear", r);
            }
        }
        "mouse-move" => {
            if let (Some(x), Some(y)) = (ev.x, ev.y) {
                c.move_to((x * sw) as i32, (y * sh) as i32);
            }
        }
        "mouse-move-rel" => {
            if let (Some(dx), Some(dy)) = (ev.dx, ev.dy) {
                let (rx, ry) = ((dx * sw).round() as i32, (dy * sh).round() as i32);
                let r = if c.ui.rel(rx, ry) { Ok(()) } else { c.eng.move_mouse(rx, ry, Coordinate::Rel) };
                c.note("move-rel", r);
            }
        }
        "mouse-click" => {
            let r = if c.ui.btn(0, None) { Ok(()) } else { c.eng.button(Button::Left, Direction::Click) };
            c.note("click-left", r);
        }
        "mouse-right-click" => {
            let r = if c.ui.btn(1, None) { Ok(()) } else { c.eng.button(Button::Right, Direction::Click) };
            c.note("click-right", r);
        }
        "mouse-middle-click" => {
            let r = if c.ui.btn(2, None) { Ok(()) } else { c.eng.button(Button::Middle, Direction::Click) };
            c.note("click-middle", r);
        }
        "mouse-down" => {
            let r = if c.ui.btn(0, Some(true)) { Ok(()) } else { c.eng.button(Button::Left, Direction::Press) };
            c.note("press-left", r);
        }
        "mouse-up" => {
            let r = if c.ui.btn(0, Some(false)) { Ok(()) } else { c.eng.button(Button::Left, Direction::Release) };
            c.note("release-left", r);
        }
        "mouse-scroll" => {
            if let Some(dy) = ev.dy {
                let l = dy as i32;
                if l != 0 {
                    let r = if c.ui.wheel(l, 0) { Ok(()) } else { c.eng.scroll(l, Axis::Vertical) };
                    c.note("scroll-v", r);
                }
            }
            if let Some(dx) = ev.dx {
                let l = dx as i32;
                if l != 0 {
                    let r = if c.ui.wheel(0, l) { Ok(()) } else { c.eng.scroll(l, Axis::Horizontal) };
                    c.note("scroll-h", r);
                }
            }
        }
        "key-down" | "key-up" => {
            let down = ev.event_type == "key-down";
            let raw = ev.key.as_deref().unwrap_or("");
            let mapped = ev.key.as_deref().and_then(key_from_str).or_else(|| ev.code.as_deref().and_then(key_from_str));
            if matches!(mapped, Some(Key::CapsLock)) {
                if down {
                    let r = c.eng.key(Key::CapsLock, Direction::Click);
                    c.note("caps-click", r);
                }
            } else {
            if matches!(mapped, Some(Key::Shift)) {
                c.shift_held = down;
                c.auto_shift = false;
            }
            let need = wants_shift(raw) && !c.shift_held;
            match mapped {
                Some(k) => {
                    if down && need {
                        c.shift(true, "auto-shift-down");
                        c.auto_shift = true;
                    }
                    let r = c.eng.key(k, if down { Direction::Press } else { Direction::Release });
                    c.note(if down { "key-down" } else { "key-up" }, r);
                    if !down && c.auto_shift {
                        c.shift(false, "auto-shift-up");
                        c.auto_shift = false;
                    }
                }
                None => eprintln!("[amni-control] unmapped {} key={:?} code={:?}", ev.event_type, ev.key, ev.code),
            }
            }
        }
        _ => {}
    }
    c.heal();
    None
}
fn capture_command(line: &str) -> Option<String> {
    let v: serde_json::Value = serde_json::from_str(line).ok()?;
    let t = v.get("type")?.as_str()?;
    if !matches!(t, "capture-start" | "capture-stop" | "capture-idr" | "capture-status" | "capture-update") {
        return None;
    }
    #[cfg(windows)]
    {
        return Some(capture::command(&v));
    }
    #[cfg(not(windows))]
    {
        Some(format!("{{\"type\":\"capture-status\",\"ok\":false,\"reason\":\"unsupported\"}}\n"))
    }
}

pub fn land_verdict(age_ms: u64, dx: i32, dy: i32) -> i8 {
    match age_ms {
        a if a < SETTLE_MS => V_EARLY,
        a if a > STALE_MS => V_STALE,
        _ => (dx.abs() <= LAND_TOL && dy.abs() <= LAND_TOL).then_some(V_LAND).unwrap_or(V_MISS),
    }
}
pub fn env_port(key: &str, fallback: u16) -> u16 {
    std::env::var(key).ok().and_then(|v| v.parse::<u16>().ok()).filter(|p| *p > 0).unwrap_or(fallback)
}
fn spawn_watchdog(ctl: Arc<Mutex<Ctl>>) {
    std::thread::spawn(move || {
        let mut stuck = 0;
        loop {
            std::thread::sleep(Duration::from_secs(2));
            stuck = match ctl.try_lock() {
                Err(TryLockError::WouldBlock) => stuck + 1,
                _ => 0,
            };
            if stuck >= STUCK_TICKS {
                eprintln!("[amni-control] input lock held {}s - blocked inside the OS input call, exiting for host respawn", stuck * 2);
                std::process::exit(4);
            }
        }
    });
}
#[cfg(windows)]
fn detach_console_and_log() {
    use std::fs::OpenOptions;
    use std::os::windows::io::AsRawHandle;
    use windows::Win32::Foundation::HANDLE;
    use windows::Win32::System::Console::{FreeConsole, SetStdHandle, STD_ERROR_HANDLE, STD_OUTPUT_HANDLE};
    unsafe { let _ = FreeConsole(); }
    let Some(appdata) = std::env::var_os("APPDATA") else { return };
    let mut p = std::path::PathBuf::from(appdata);
    p.push("amni-connect");
    let _ = std::fs::create_dir_all(&p);
    p.push("amni-control.log");
    let Ok(f) = OpenOptions::new().create(true).append(true).open(&p) else { return };
    let h = HANDLE(f.as_raw_handle() as isize);
    unsafe {
        let _ = SetStdHandle(STD_ERROR_HANDLE, h);
        let _ = SetStdHandle(STD_OUTPUT_HANDLE, h);
    }
    std::mem::forget(f);
}

#[tokio::main]
async fn main() -> Result<(), Box<dyn std::error::Error>> {
    #[cfg(windows)]
    detach_console_and_log();
    env_logger::Builder::new().filter_level(log::LevelFilter::Error).parse_default_env().init();
    let dpi = make_dpi_aware();
    let ctl = Arc::new(Mutex::new(Ctl::new()?));
    {
        let c = lock_ctl(&ctl);
        eprintln!("[amni-control] v{} ready display {}x{} dpi-aware={}", env!("CARGO_PKG_VERSION"), c.sw, c.sh, dpi);
    }
    spawn_watchdog(Arc::clone(&ctl));
    #[cfg(windows)]
    capture::spawn();
    let listener = TcpListener::bind(("127.0.0.1", env_port("AMNI_CTL_PORT", 7878))).await?;
    loop {
        let (stream, _) = listener.accept().await?;
        let ctl = Arc::clone(&ctl);
        tokio::spawn(async move {
            let (r, mut w) = stream.into_split();
            let mut lines = BufReader::new(r).lines();
            while let Ok(Some(line)) = lines.next_line().await {
                if let Some(reply) = capture_command(&line) {
                    if w.write_all(reply.as_bytes()).await.is_err() {
                        break;
                    }
                    continue;
                }
                let Ok(ev) = serde_json::from_str::<InputEvent>(&line) else {
                    // a non-JSON line is a foreign protocol (e.g. a web page POSTing HTTP at this port) - drop it before any body line is replayed as input
                    if serde_json::from_str::<serde_json::Value>(&line).is_err() {
                        break;
                    }
                    continue;
                };
                let reply = {
                    let mut c = lock_ctl(&ctl);
                    apply(&mut c, &ev)
                };
                if let Some(m) = reply {
                    if w.write_all(m.as_bytes()).await.is_err() {
                        break;
                    }
                }
            }
        });
    }
}
#[cfg(test)]
mod tests {
    #[test]
    #[ignore]
    fn uinput_pointer_registers() {
        std::env::set_var("XDG_SESSION_TYPE", "wayland");
        let p = crate::ptr::Ptr::new(3440, 1440);
        std::thread::sleep(std::time::Duration::from_secs(20));
        drop(p);
    }
    use super::*;
    #[test]
    fn maps_laptop_keys() {
        assert!(matches!(key_from_str("Space"), Some(Key::Unicode(' '))));
        assert!(matches!(key_from_str(" "), Some(Key::Unicode(' '))));
        assert!(matches!(key_from_str("a"), Some(Key::Unicode('a'))));
        assert!(matches!(key_from_str("KeyA"), Some(Key::Unicode('a'))));
        assert!(matches!(key_from_str("Digit7"), Some(Key::Unicode('7'))));
        assert!(matches!(key_from_str("Enter"), Some(Key::Return)));
        assert!(matches!(key_from_str("F12"), Some(Key::F12)));
        assert!(key_from_str("Unidentified").is_none());
    }
    #[test]
    fn shifted_chars_resolve_to_their_physical_key() {
        assert!(matches!(key_from_str("A"), Some(Key::Unicode('a'))));
        assert!(matches!(key_from_str("Z"), Some(Key::Unicode('z'))));
        assert!(matches!(key_from_str("!"), Some(Key::Unicode('1'))));
        assert!(matches!(key_from_str("?"), Some(Key::Unicode('/'))));
        assert!(matches!(key_from_str(":"), Some(Key::Unicode(';'))));
        assert!(matches!(key_from_str("~"), Some(Key::Unicode('`'))));
        assert!(matches!(key_from_str("1"), Some(Key::Unicode('1'))));
        assert!(matches!(key_from_str("/"), Some(Key::Unicode('/'))));
    }
    #[test]
    fn only_shifted_chars_ask_for_shift() {
        assert!(wants_shift("A"));
        assert!(wants_shift("!"));
        assert!(wants_shift("?"));
        assert!(!wants_shift("a"));
        assert!(!wants_shift("1"));
        assert!(!wants_shift("Shift"));
        assert!(!wants_shift("KeyA"));
        assert!(!wants_shift("Enter"));
    }
    #[cfg(windows)]
    fn physical_primary() -> (u32, u32) {
        use windows::core::PCWSTR;
        use windows::Win32::Graphics::Gdi::{EnumDisplaySettingsW, DEVMODEW, ENUM_CURRENT_SETTINGS};
        let mut dm = DEVMODEW { dmSize: std::mem::size_of::<DEVMODEW>() as u16, ..Default::default() };
        let _ = unsafe { EnumDisplaySettingsW(PCWSTR::null(), ENUM_CURRENT_SETTINGS, &mut dm) };
        (dm.dmPelsWidth, dm.dmPelsHeight)
    }
    #[cfg(windows)]
    #[test]
    fn normalized_coords_reach_the_physical_edge() {
        assert!(make_dpi_aware());
        let (pw, ph) = physical_primary();
        assert!(pw > 0 && ph > 0);
        let eng = Enigo::new(&Settings::default()).unwrap();
        let (sw, sh) = eng.main_display().unwrap();
        assert_eq!(
            (sw as u32, sh as u32),
            (pw, ph),
            "main_display must report physical pixels or normalized 1.0 lands short by the DPI scale"
        );
    }
}
#[cfg(test)]
mod verdict_tests {
    use super::*;
    #[test]
    fn a_move_still_settling_is_not_judged() {
        assert_eq!(land_verdict(10, 500, 500), V_EARLY);
    }
    #[test]
    fn a_landed_move_clears_the_miss_counter() {
        assert_eq!(land_verdict(80, 2, -3), V_LAND);
    }
    #[test]
    fn a_move_that_missed_inside_the_window_counts() {
        assert_eq!(land_verdict(80, 95, 156), V_MISS);
    }
    #[test]
    fn anthony_touching_his_own_mouse_later_is_not_a_miss() {
        assert_eq!(land_verdict(90_000, 95, 156), V_STALE);
        assert_eq!(land_verdict(STALE_MS + 1, 95, 156), V_STALE);
    }
    #[test]
    fn the_window_edges_stay_judgeable() {
        assert_eq!(land_verdict(SETTLE_MS, 0, 0), V_LAND);
        assert_eq!(land_verdict(STALE_MS, 99, 0), V_MISS);
    }
    #[test]
    fn env_port_falls_back_on_junk() {
        assert_eq!(env_port("AMNI_PORT_TEST_UNSET_KEY", 7878), 7878);
        std::env::set_var("AMNI_PORT_TEST_KEY", "0");
        assert_eq!(env_port("AMNI_PORT_TEST_KEY", 7878), 7878);
        std::env::set_var("AMNI_PORT_TEST_KEY", "7979");
        assert_eq!(env_port("AMNI_PORT_TEST_KEY", 7878), 7979);
    }
}
