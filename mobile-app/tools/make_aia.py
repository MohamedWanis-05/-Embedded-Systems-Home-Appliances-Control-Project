#!/usr/bin/env python3
"""
make_aia.py - Generates the MIT App Inventor project HomeControl.aia.

The .aia is a zip with three files:
  youngandroidproject/project.properties   app settings
  src/appinventor/ai_student/HomeControl/Screen1.scm   designer (components)
  src/appinventor/ai_student/HomeControl/Screen1.bky   blocks (Blockly XML)

Versions match App Inventor release nb-YaVersion 232 (blocks language 37);
newer App Inventor servers upgrade older projects automatically on import.

Usage: python3 make_aia.py [output.aia]
"""
import json
import sys
import zipfile
from xml.sax.saxutils import escape

PROJECT = "HomeControl"
USER = "ai_student"
YA_VERSION = "232"
BLOCKS_VERSION = "37"

# ============================================================================
# Designer (Screen1.scm)
# ============================================================================
_uuid = [1000]


def comp(ctype, name, version, children=None, **props):
    _uuid[0] += 7919
    c = {"$Name": name, "$Type": ctype, "$Version": str(version), "Uuid": str(_uuid[0])}
    for k, v in props.items():
        c[k] = str(v)
    if children is not None:
        c["$Components"] = children
    return c


V = dict(Button=7, Label=5, HorizontalArrangement=3, VerticalArrangement=3,
         TextBox=14, ListPicker=9, ListView=10, Clock=4, BluetoothClient=8,
         Notifier=6, TinyDB=3)

# Palette
BLUE, BLUE_DARK = "&HFF3F51B5", "&HFF303F9F"
RED, GREEN, GREY = "&HFFE53935", "&HFF43A047", "&HFF757575"
TEXT, MUTED = "&HFF212121", "&HFF757575"
WHITE, PAGE = "&HFFFFFFFF", "&HFFECEFF1"
OK_BG, OK_FG = "&HFFE8F5E9", "&HFF2E7D32"
FILL = "-2"   # fill parent


def pct(n):
    """App Inventor stores 'n percent of the screen' as -1000 - n."""
    return str(-1000 - n)


def label(name, text, size=16, bold=False, color=TEXT, **kw):
    p = dict(Text=text, FontSize=size, TextColor=color)
    if bold:
        p["FontBold"] = "True"
    p.update(kw)
    return comp("Label", name, V["Label"], **p)


def button(name, text, color=BLUE, width=None, size=16):
    p = dict(Text=text, BackgroundColor=color, TextColor=WHITE, FontBold="True",
             FontSize=size, Shape="1", Height="48")
    if width:
        p["Width"] = width
    return comp("Button", name, V["Button"], **p)


def row(name, children, **kw):
    p = dict(Width=FILL, AlignVertical="2", AlignHorizontal="3")
    p.update(kw)
    return comp("HorizontalArrangement", name, V["HorizontalArrangement"], children, **p)


def gap(name, h=12):
    """Vertical space between cards."""
    return label(name, "", 4, Height=str(h), Width=FILL)


def hgap(name, w=2):
    """Horizontal space between buttons (w percent)."""
    return label(name, "", 4, Width=pct(w))


def card(name, title, children):
    """White box, 94% wide, with a small grey heading."""
    inner = [label(name + "Title", title, 13, bold=True, color=MUTED, Width=FILL)] + children
    return comp("VerticalArrangement", name, V["VerticalArrangement"], inner,
                Width=pct(94), BackgroundColor=WHITE, AlignHorizontal="3")


def pad(name, h=6):
    return label(name, "", 4, Height=str(h), Width=FILL)


components = [
    gap("GapTop", 10),

    # ---- Connection -------------------------------------------------------
    card("CardConn", "  BLUETOOTH", [
        row("RowConnect", [
            comp("ListPicker", "LstConnect", V["ListPicker"], Text="Connect", Title="Choose the HC-05",
                 BackgroundColor=BLUE, TextColor=WHITE, FontBold="True", FontSize="16",
                 Shape="1", Height="48", Width=pct(44)),
            hgap("GapConnect", 3),
            button("BtnDisconnect", "Disconnect", GREY, width=pct(44)),
        ]),
        label("LblConn", "Not connected", 14, color=MUTED, TextAlignment="1", Width=FILL),
        pad("PadConn"),
    ]),
    gap("Gap1"),

    # ---- Temperature ------------------------------------------------------
    card("CardTemp", "  ROOM TEMPERATURE", [
        label("LblTemp", "-- \u00b0C", 48, bold=True, TextAlignment="1", Width=FILL),
        label("LblAlarm", "Temperature normal", 15, bold=True, color=OK_FG,
              BackgroundColor=OK_BG, TextAlignment="1", Width=pct(80), Height="34"),
        pad("PadTemp1", 8),
        row("RowLimit", [
            comp("TextBox", "TxtLimit", V["TextBox"], Hint="Limit \u00b0C", NumbersOnly="True",
                 FontSize="16", Width=pct(28)),
            hgap("GapLimit1", 2),
            button("BtnSetLimit", "Set limit", width=pct(30)),
            hgap("GapLimit2", 2),
            label("LblLimit", "Limit: -- \u00b0C", 16, bold=True, Width=pct(30), TextAlignment="1"),
        ]),
        pad("PadTemp2"),
    ]),
    gap("Gap2"),

    # ---- Appliances -------------------------------------------------------
    card("CardDev", "  APPLIANCES", [
        row("RowLamp", [
            label("LblLamp", "Lamp: OFF", 20, bold=True, Width=pct(44)),
            button("BtnLampOn", "ON", GREEN, width=pct(22)),
            hgap("GapLamp", 3),
            button("BtnLampOff", "OFF", RED, width=pct(22)),
        ]),
        pad("PadDev1", 8),
        row("RowPlug", [
            label("LblPlug", "Plug: OFF", 20, bold=True, Width=pct(44)),
            button("BtnPlugOn", "ON", GREEN, width=pct(22)),
            hgap("GapPlug", 3),
            button("BtnPlugOff", "OFF", RED, width=pct(22)),
        ]),
        pad("PadDev2"),
    ]),
    gap("Gap3"),

    # ---- Door -------------------------------------------------------------
    card("CardDoor", "  DOOR", [
        row("RowDoor", [
            label("LblDoor", "--", 24, bold=True, Width=pct(60)),
            button("BtnClearLog", "Clear log", GREY, width=pct(28), size=14),
        ]),
        label("HdrLog", "History (newest first)", 13, color=MUTED, Width=FILL),
        comp("ListView", "LvLog", V["ListView"], Width=FILL, Height="260", FontSize="15",
             BackgroundColor=WHITE, TextColor=TEXT),
    ]),
    gap("GapBottom", 16),

    # ---- Non-visible ------------------------------------------------------
    comp("BluetoothClient", "BT", V["BluetoothClient"]),
    comp("Clock", "ClkPoll", V["Clock"], TimerInterval="100", TimerAlwaysFires="False"),
    comp("Clock", "ClkTime", V["Clock"], TimerEnabled="False"),
    comp("Notifier", "Notifier1", V["Notifier"]),
    comp("TinyDB", "DB", V["TinyDB"], Namespace="HomeControl"),
]

form = {
    "authURL": ["ai2.appinventor.mit.edu"],
    "YaVersion": YA_VERSION,
    "Source": "Form",
    "Properties": {
        "$Name": "Screen1", "$Type": "Form", "$Version": "31", "Uuid": "0",
        "AppName": PROJECT, "Title": "Smart Home Control",
        "AlignHorizontal": "3", "Scrollable": "True", "BackgroundColor": PAGE, "Sizing": "Responsive",
        "ShowListsAsJson": "True", "ActionBar": "True",
        "Theme": "AppTheme.Light.DarkActionBar",
        "PrimaryColor": BLUE, "PrimaryColorDark": BLUE_DARK, "AccentColor": "&HFFFF4081",
        "VersionCode": "1", "VersionName": "1.0",
        "$Components": components,
    },
}

scm = "#|\n$JSON\n" + json.dumps(form, ensure_ascii=False, separators=(",", ":")) + "\n|#"

# ============================================================================
# Blocks (Screen1.bky) - tiny DSL that emits App Inventor Blockly XML
# ============================================================================
TYPES = {}


def _collect(c):
    TYPES[c["$Name"]] = c["$Type"]
    for ch in c.get("$Components", []):
        _collect(ch)


for _c in components:
    _collect(_c)
TYPES["Screen1"] = "Form"


def b(btype, fields=None, values=None, statements=None, mutation=None, nxt=None, xy=None):
    """Build one block (and optional next block) as XML text."""
    attrs = f' type="{btype}"'
    if xy:
        attrs += f' x="{xy[0]}" y="{xy[1]}"'
    out = [f"<block{attrs}>"]
    if mutation is not None:
        out.append(mutation)
    for k, v in (fields or {}).items():
        out.append(f'<field name="{k}">{escape(str(v))}</field>')
    for k, v in (values or {}).items():
        if v is not None:
            out.append(f'<value name="{k}">{v}</value>')
    for k, v in (statements or {}).items():
        if v:
            out.append(f'<statement name="{k}">{v}</statement>')
    if nxt:
        out.append(f"<next>{nxt}</next>")
    out.append("</block>")
    return "".join(out)


def seq(*stmts):
    """Chain statement blocks: each one becomes the <next> of the previous."""
    stmts = [s for s in stmts if s]
    if not stmts:
        return ""
    result = stmts[-1]
    for s in reversed(stmts[:-1]):
        # insert <next> before the final </block> of s
        assert s.endswith("</block>")
        result = s[: -len("</block>")] + f"<next>{result}</next></block>"
    return result


def _mut_comp(name, extra):
    return (f'<mutation component_type="{TYPES[name]}" is_generic="false" '
            f'instance_name="{name}" {extra}></mutation>')


# --- component blocks ---
def event(name, ev, body, xy):
    return b("component_event", {"COMPONENT_SELECTOR": name}, statements={"DO": body},
             mutation=_mut_comp(name, f'event_name="{ev}"'), xy=xy)


def call(name, method, *args):
    return b("component_method", {"COMPONENT_SELECTOR": name},
             values={f"ARG{i}": a for i, a in enumerate(args)},
             mutation=_mut_comp(name, f'method_name="{method}"'))


def setp(name, prop, value):
    return b("component_set_get", {"COMPONENT_SELECTOR": name, "PROP": prop}, values={"VALUE": value},
             mutation=_mut_comp(name, f'set_or_get="set" property_name="{prop}"'))


def getp(name, prop):
    return b("component_set_get", {"COMPONENT_SELECTOR": name, "PROP": prop},
             mutation=_mut_comp(name, f'set_or_get="get" property_name="{prop}"'))


# --- values ---
def txt(s):
    return b("text", {"TEXT": s})


def num(n):
    return b("math_number", {"NUM": n})


def join(*parts):
    return b("text_join", values={f"ADD{i}": p for i, p in enumerate(parts)},
             mutation=f'<mutation items="{len(parts)}"></mutation>')


def eq_text(a, c):
    return b("text_compare", {"OP": "EQUAL"}, values={"TEXT1": a, "TEXT2": c})


def gt(a, c):
    return b("math_compare", {"OP": "GT"}, values={"A": a, "B": c})


def starts_at(text, piece):
    return b("text_starts_at", values={"TEXT": text, "PIECE": piece})


def is_empty(text):
    return b("text_isEmpty", values={"VALUE": text})


def trim(text):
    return b("text_trim", values={"TEXT": text})


def split(text, at, mode="SPLIT"):
    return b("text_split", {"OP": mode}, values={"TEXT": text, "AT": at},
             mutation=f'<mutation mode="{mode}"></mutation>')


def item(lst, index):
    return b("lists_select_item", values={"LIST": lst, "NUM": num(index) if isinstance(index, int) else index})


def empty_list():
    return b("lists_create_with", mutation='<mutation items="0"></mutation>')


def insert(lst, index, value):
    return b("lists_insert_item", values={"LIST": lst, "INDEX": num(index), "ITEM": value})


def rgb(r, g, bl):
    lst = b("lists_create_with", values={"ADD0": num(r), "ADD1": num(g), "ADD2": num(bl)},
            mutation='<mutation items="3"></mutation>')
    return b("color_make_color", values={"COLORLIST": lst})


def color(kind):
    return b(f"color_{kind}", {"COLOR": {"red": "#ff0000", "green": "#00ff00", "dark_gray": "#444444"}[kind]})


# --- variables and control ---
def gvar(name):
    return b("lexical_variable_get", {"VAR": f"global {name}"})


def gset(name, value):
    return b("lexical_variable_set", {"VAR": f"global {name}"}, values={"VALUE": value})


def lvar(name):
    return b("lexical_variable_get", {"VAR": name})


def gdecl(name, value, xy):
    return b("global_declaration", {"NAME": name}, values={"VALUE": value}, xy=xy)


def if_(cond, then, otherwise=None):
    mut = '<mutation else="1"></mutation>' if otherwise else None
    st = {"DO0": then}
    if otherwise:
        st["ELSE"] = otherwise
    return b("controls_if", values={"IF0": cond}, statements=st, mutation=mut)


def if_chain(cases, otherwise=None):
    """[(cond, body), ...] -> if / else if ... / else."""
    n_elif = len(cases) - 1
    mut = f'<mutation elseif="{n_elif}"{" else=\"1\"" if otherwise else ""}></mutation>'
    vals, st = {}, {}
    for i, (c, body) in enumerate(cases):
        vals[f"IF{i}"] = c
        st[f"DO{i}"] = body
    if otherwise:
        st["ELSE"] = otherwise
    return b("controls_if", values=vals, statements=st, mutation=mut)


def while_(cond, body):
    return b("controls_while", values={"TEST": cond}, statements={"DO": body})


def proc(name, args, body, xy):
    mut = "<mutation>" + "".join(f'<arg name="{a}"></arg>' for a in args) + "</mutation>"
    fields = {"NAME": name}
    for i, a in enumerate(args):
        fields[f"VAR{i}"] = a
    return b("procedures_defnoreturn", fields, statements={"STACK": body}, mutation=mut, xy=xy)


def func(name, args, result, xy):
    mut = "<mutation>" + "".join(f'<arg name="{a}"></arg>' for a in args) + "</mutation>"
    fields = {"NAME": name}
    for i, a in enumerate(args):
        fields[f"VAR{i}"] = a
    return b("procedures_defreturn", fields, values={"RETURN": result}, mutation=mut, xy=xy)


def _call_mut(name, args):
    return f'<mutation name="{name}">' + "".join(f'<arg name="{a}"></arg>' for a in args) + "</mutation>"


def pcall(name, args, *vals):
    return b("procedures_callnoreturn", {"PROCNAME": name},
             values={f"ARG{i}": v for i, v in enumerate(vals)}, mutation=_call_mut(name, args))


def fcall(name, args, *vals):
    return b("procedures_callreturn", {"PROCNAME": name},
             values={f"ARG{i}": v for i, v in enumerate(vals)}, mutation=_call_mut(name, args))


DEG = " °C"
NL = "\\n"   # App Inventor turns the two characters \n into a newline

blocks = []
X = [0]


def place(block_fn, *a, height=200):
    """Lay top-level blocks out in a column so they don't overlap on import."""
    xy = (20, X[0])
    X[0] += height
    blocks.append(block_fn(*a, xy=xy))


# ---------------- Globals ----------------
place(gdecl, "buffer", txt(""), height=50)      # received bytes not yet split into lines
place(gdecl, "parts", empty_list(), height=50)  # scratch list for splitting
place(gdecl, "fields", empty_list(), height=50) # fields of the last STATUS line
place(gdecl, "doorLog", empty_list(), height=80)

# ---------------- Startup: load the saved door log ----------------
place(event, "Screen1", "Initialize", seq(
    gset("doorLog", call("DB", "GetValue", txt("doorLog"), empty_list())),
    setp("LvLog", "Elements", gvar("doorLog")),
), height=150)

# ---------------- Connect / disconnect ----------------
place(event, "LstConnect", "BeforePicking",
      setp("LstConnect", "Elements", getp("BT", "AddressesAndNames")), height=100)

place(event, "LstConnect", "AfterPicking",
      if_(call("BT", "Connect", getp("LstConnect", "Selection")),
          seq(setp("LblConn", "Text", txt("Connected")),
              gset("buffer", txt("")),
              pcall("send", ["command"], txt("STATUS?"))),
          setp("LblConn", "Text", txt("Connection failed - try again"))),
      height=230)

place(event, "BtnDisconnect", "Click", seq(
    call("BT", "Disconnect"),
    setp("LblConn", "Text", txt("Not connected")),
), height=130)

# ---------------- send(command): adds the newline the board expects ----------------
place(proc, "send", ["command"],
      if_(getp("BT", "IsConnected"),
          call("BT", "SendText", join(lvar("command"), txt(NL))),
          call("Notifier1", "ShowAlert", txt("Not connected to the board"))),
      height=180)

# ---------------- Buttons ----------------
for btn, cmd in [("BtnLampOn", "LAMP:1"), ("BtnLampOff", "LAMP:0"),
                 ("BtnPlugOn", "PLUG:1"), ("BtnPlugOff", "PLUG:0")]:
    place(event, btn, "Click", pcall("send", ["command"], txt(cmd)), height=90)

place(event, "BtnSetLimit", "Click",
      if_(is_empty(getp("TxtLimit", "Text")),
          call("Notifier1", "ShowAlert", txt("Type a whole number first, e.g. 30")),
          pcall("send", ["command"], join(txt("LIMIT:"), getp("TxtLimit", "Text")))),
      height=200)

place(event, "BtnClearLog", "Click", seq(
    gset("doorLog", empty_list()),
    setp("LvLog", "Elements", gvar("doorLog")),
    call("DB", "StoreValue", txt("doorLog"), gvar("doorLog")),
), height=160)

# ---------------- Receiving: poll every 100 ms, split into lines ----------------
place(event, "ClkPoll", "Timer",
      if_(getp("BT", "IsConnected"),
          if_(gt(call("BT", "BytesAvailableToReceive"), num(0)), seq(
              gset("buffer", join(gvar("buffer"),
                                  call("BT", "ReceiveText", call("BT", "BytesAvailableToReceive")))),
              while_(gt(starts_at(gvar("buffer"), txt(NL)), num(0)), seq(
                  gset("parts", split(gvar("buffer"), txt(NL), "SPLITATFIRST")),
                  gset("buffer", item(gvar("parts"), 2)),
                  pcall("processLine", ["line"], trim(item(gvar("parts"), 1))),
              )),
          ))),
      height=360)

# ---------------- processLine(line): one message from the board ----------------
# key = text before the first ':', val = text after it
KEY = item(split(lvar("line"), txt(":"), "SPLITATFIRST"), 1)
VAL = item(split(lvar("line"), txt(":"), "SPLITATFIRST"), 2)

ack_body = if_chain([
    (eq_text(item(split(VAL, txt(":"), "SPLITATFIRST"), 1), txt("LAMP")),
     pcall("showLamp", ["v"], item(split(VAL, txt(":"), "SPLITATFIRST"), 2))),
    (eq_text(item(split(VAL, txt(":"), "SPLITATFIRST"), 1), txt("PLUG")),
     pcall("showPlug", ["v"], item(split(VAL, txt(":"), "SPLITATFIRST"), 2))),
    (eq_text(item(split(VAL, txt(":"), "SPLITATFIRST"), 1), txt("LIMIT")),
     setp("LblLimit", "Text", join(txt("Limit: "), item(split(VAL, txt(":"), "SPLITATFIRST"), 2), txt(DEG)))),
])

status_body = seq(
    gset("fields", split(VAL, txt(","))),
    pcall("showLamp", ["v"], fcall("field", ["i"], num(1))),
    pcall("showPlug", ["v"], fcall("field", ["i"], num(2))),
    pcall("showDoor", ["state"], fcall("field", ["i"], num(3))),
    setp("LblTemp", "Text", join(fcall("field", ["i"], num(4)), txt(DEG))),
    pcall("showAlarm", ["v"], fcall("field", ["i"], num(5))),
    setp("LblLimit", "Text", join(txt("Limit: "), fcall("field", ["i"], num(6)), txt(DEG))),
)

place(proc, "processLine", ["line"],
      if_(gt(starts_at(lvar("line"), txt(":")), num(0)),
          if_chain([
              (eq_text(KEY, txt("TEMP")), setp("LblTemp", "Text", join(VAL, txt(DEG)))),
              (eq_text(KEY, txt("DOOR")), pcall("doorChanged", ["state"], VAL)),
              (eq_text(KEY, txt("ALARM")), pcall("showAlarm", ["v"], VAL)),
              (eq_text(KEY, txt("ACK")), ack_body),
              (eq_text(KEY, txt("STATUS")), status_body),
              (eq_text(KEY, txt("ERR")),
               call("Notifier1", "ShowAlert", join(txt("Board rejected: "), VAL))),
          ])),
      height=700)

# field(i): value of the i-th "KEY=value" pair in the STATUS line
place(func, "field", ["i"],
      item(split(item(gvar("fields"), lvar("i")), txt("=")), 2), height=120)

# ---------------- Display helpers ----------------
place(proc, "showLamp", ["v"],
      if_(eq_text(lvar("v"), txt("1")),
          setp("LblLamp", "Text", txt("Lamp: ON")),
          setp("LblLamp", "Text", txt("Lamp: OFF"))), height=170)

place(proc, "showPlug", ["v"],
      if_(eq_text(lvar("v"), txt("1")),
          setp("LblPlug", "Text", txt("Plug: ON")),
          setp("LblPlug", "Text", txt("Plug: OFF"))), height=170)

place(proc, "showAlarm", ["v"],
      if_(eq_text(lvar("v"), txt("1")),
          seq(setp("LblAlarm", "Text", txt("\u26a0 Temperature above limit!")),
              setp("LblAlarm", "BackgroundColor", rgb(229, 57, 53)),
              setp("LblAlarm", "TextColor", rgb(255, 255, 255)),
              call("Notifier1", "ShowAlert", txt("ALERT: temperature is above the limit!"))),
          seq(setp("LblAlarm", "Text", txt("Temperature normal")),
              setp("LblAlarm", "BackgroundColor", rgb(232, 245, 233)),
              setp("LblAlarm", "TextColor", rgb(46, 125, 50)))),
      height=300)

# showDoor(state): OPEN in red, CLOSED in green
place(proc, "showDoor", ["state"], seq(
    setp("LblDoor", "Text", lvar("state")),
    if_(eq_text(lvar("state"), txt("OPEN")),
        setp("LblDoor", "TextColor", rgb(229, 57, 53)),
        setp("LblDoor", "TextColor", rgb(46, 125, 50))),
), height=200)

# doorChanged(state): show it, add a time-stamped entry at the top, save
place(proc, "doorChanged", ["state"], seq(
    pcall("showDoor", ["state"], lvar("state")),
    insert(gvar("doorLog"), 1,
           join(call("ClkTime", "FormatDateTime", call("ClkTime", "Now"), txt("dd/MM/yyyy  HH:mm:ss")),
                txt("   Door "), lvar("state"))),
    setp("LvLog", "Elements", gvar("doorLog")),
    call("DB", "StoreValue", txt("doorLog"), gvar("doorLog")),
), height=260)

bky = ('<xml xmlns="https://developers.google.com/blockly/xml">'
       + "".join(blocks)
       + f'<yacodeblocks xmlns="https://appinventor.mit.edu/ns/project/" '
         f'ya-version="{YA_VERSION}" language-version="{BLOCKS_VERSION}"></yacodeblocks>'
       + "</xml>")

# ============================================================================
# project.properties and zip
# ============================================================================
props = f"""main=appinventor.{USER}.{PROJECT}.Screen1
name={PROJECT}
assets=../assets
source=../src
build=../build
versioncode=1
versionname=1.0
useslocation=False
aname={PROJECT}
sizing=Responsive
showlistsasjson=True
tutorialurl=
subsetjson=
actionbar=True
theme=AppTheme.Light.DarkActionBar
color.primary=&HFF3F51B5
color.primary.dark=&HFF303F9F
color.accent=&HFFFF4081
defaultfilescope=App
"""

out = sys.argv[1] if len(sys.argv) > 1 else f"{PROJECT}.aia"
base = f"src/appinventor/{USER}/{PROJECT}/"
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("youngandroidproject/project.properties", props)
    z.writestr(base + "Screen1.scm", scm)
    z.writestr(base + "Screen1.bky", bky)
print(f"wrote {out}: {len(blocks)} top-level blocks")
