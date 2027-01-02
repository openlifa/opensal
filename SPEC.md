# opensal Specification, version 0.8.6 (draft)

A program's surfaces upon a screen it shares with others: how it has one, how it draws, and how it
learns what a person did there.

## 1. Scope

1.1 opensal answers one question: several programs share a screen, so how does one of them have its
part of it. It defines **surfaces** --- windows, dialogs and what pops up beside them ---, their pictures,
the keys and the pointer of a person while they are at them, the text a person writes there, and what
passes from one program to another by a person's hand.

1.2 It refers to openhal 0.8 and defines nothing again that is defined there: the conversation of a
provider and its user (§3.5 to §3.12), shared memory, a picture's layout (§6.5), the place of a key (§6.10).
openhal is what a device is, and is there without a desktop; opensal is there once a second program is.

1.3 Out of scope, because a program answers for it that has nothing to do with a window: notifications,
the tray, starting programs, the list of windows. Out of scope as well: where a window lies
on a screen, which no program is told or may say.

1.4 **Nothing here is any system's.** A program that speaks opensal is the same upon another system's
desktop, upon a desktop of its own, and in memory where nobody looks.

1.5 A clause that is marked `[SURFACE-…]` is checked by the conformance suite (§12).

## 2. The conversation

2.1 A program speaks to a **provider** over one connection of openkal's that carries messages and
handles. The variable `OPENSAL` says where the provider is: the path of a program, which is started with one end
of the connection as its input, or `local:` and the path of a name at which one listens. [SURFACE-REACHED]

2.2 The conversation is openhal's: the provider speaks first (`hello`, with the interface
`opensal.surface@0.8`, or `refused`), numbers name shared memory (`memory`, `forget`), `gone` ends a surface's number, and
`ended` ends everything. A program that ends takes its surfaces with it. Where two sides share no memory
there is a second form (§10). [SURFACE-HELLO]

2.3 What a provider can do is divided into **parts, each there whole or not at all**. A program learns
which there are from `hello`, and does without the others. What it says of one that is not there is answered by nothing.
What `hello` said holds for the whole conversation, also where the program is shown at a place that has less (3.9).

| Part | What it is |
|---|---|
| `surface` | always there: windows and dialogs, their pictures, the pointer and the keyboard |
| `popup` | surfaces beside a surface (3.6) |
| `border` | a window without the provider's border (§4) |
| `cursor-picture` | a pointer the program drew (6.5) |
| `lock`, `grab` | the pointer held where it is, the keys kept from the system (6.6) |
| `touch`, `pen` | fingers and pens as such (6.7) |
| `gamepad` | gamepads, which shake too (6.8, 6.9) |
| `text` | what the system's input method makes (§7) |
| `clipboard`, `drop`, `drag` | what passes between programs: copied, dropped here, dragged from here (§8) |
| `pick` | a person chooses files for the program to read, and it has those alone (8.7) |
| `save` | and a directory, or a name to save under (8.8); only with `pick` |
| `subject` | whoever may read what the program means, and not how it looks, is brought to it (§13) |
| `ahead` | one more frame of a surface before the last one was shown (3.10) |
| `returns` | a picture's memory is the program's again with its own `shown` (3.11) |
| `far` | over a stream: frames under way, what moved, files (10.3 to 10.5) |

[SURFACE-PARTS]

2.4 **What a program says is untrusted**, as in openhal §3.12: numbers, sizes and places are checked, a picture
is pixels and nothing more, and what does not fit ends the conversation with its reason. [SURFACE-UNTRUSTED]

## 3. Surfaces

3.1 `open` makes a window, under a number of the program's choosing, from 1 to 2^30 - 1 and not in use, with a title and a
size in logical pixels. One that is `of` another is a **dialog** of it: it lies above it, and
while it is `modal` that one is told of no keys and no pointer. A connection has at most 64 surfaces. The answer is a
`state`, or `gone` with the reason. `shut` ends one at once, and what is of it goes with it; it has no answer, and the number
may be used again. [SURFACE-OPEN]

3.2 **A size has a number.** `state` says which size a surface has now, under a number that is another whenever
the size or the density is. A frame says for which it was drawn, so that a picture and the window around it
belong together while a person pulls at an edge: a provider shows no frame that was drawn for a size the surface no
longer has, and the program draws again for the one it has. [SURFACE-SIZE]

3.3 The density is in 120ths of a device pixel for a logical one, so it may be a fraction, and it changes when a
window goes to another screen. `state` gives a size twice: `width` and `height` in logical pixels, to the nearest, and `wide` and
`high` in device pixels, which are what a frame has. Sizes and places in every other message are logical. [SURFACE-DENSITY]

3.4 `state` says as well how a surface is: 1 typed to, 2 seen, 4 maximised, 8 all of the screen, 16 put away, 32 the pointer
held, 64 the keys held, 128 the border is the provider's; and how often its screen shows a picture, in thousandths a second,
or 0. A surface nobody can see is given no `shown`, and needs none. [SURFACE-STATE]

3.5 `title`, `icon`, `limits` (the least and the most size, 0 for none) and `resize` say how the program would
have a window. `become` asks for one state: 0 as it was placed, 1 maximised, 2 all of the screen, 3 put away, 4 before the
others; 2 and 4 with a person's act (§5). They are requests: `state` says what came of them. [SURFACE-BECOME]

3.6 `pop` makes a surface **beside** another: a menu, a list, a tip. It says of which rectangle of that one it
belongs, at which side, and how large it is; the provider puts it there, at the opposite side where there is no
room, and moves it along until it is all on the screen. It takes nothing (a tip), the pointer (a list
beneath a field that is typed in), or the pointer and the keys (a menu). It is made only of a surface that is typed to or
pointed at, and ends with that one, by `gone` too when a person presses elsewhere than on what popped up. One of a menu may pop from
the menu. [SURFACE-POPUP]

3.7 A person who closes a window has not closed it. `asked` says so, and the program `shut`s it, or says that it
will `stay`. One that says neither for five seconds is not answering: the provider lets the person end the program.
[SURFACE-CLOSE]

3.8 **Frames.** A picture lies in shared memory: rows of pixels of four bytes, blue, green, red and opacity, colours
multiplied by it. `frame` says where, for which size, and which rectangles are other than in the frame before, all of it
where none is named. `shown` says that a person can see it, and when; until then the program draws no other frame of that surface, but for one ahead (3.10), and
until a **later** one is shown the memory is not the program's to write, but where 3.11 gives it back sooner. A frame that 3.2 keeps from being shown is answered by `shown`
with the time 0. The opacity counts in what popped up and where the border is the program's (§4); a picture within the
provider's border is opaque, whatever it says. [SURFACE-FRAME]

3.9 **A program may be shown elsewhere while it runs**: upon another desktop, on another device, or nowhere for a while. It is
told nothing of that but what it may be told at any time, and need not know of it. [SURFACE-ELSEWHERE]

- Its surfaces are neither typed to nor seen (3.4), and are again where they come to be shown. One that is opened while the
  program is shown nowhere has its `state` as well, of the size it asked for.
- Where the size and the density are the same, the last frame is shown there and nothing is drawn anew. Where they are not, the
  size has another number (3.2), and a frame that waits is answered by `shown` with the time 0.
- What a person had begun ends. A key that is held is let go. A button that is held is let go outside of the surface, so that nothing
  is pressed by it, and the pointer leaves; a finger leaves (6.7). What is being composed is empty (7.1). What popped up is `gone`.
  Nothing is held (6.6). An act counts no more (5.2).
- The clipboard is that of the other place. What was asked for and not given yet is not there; what the program had offered is
  asked for no more.
- A part that the other place lacks (2.3) is one that nobody uses there: nothing is on the clipboard, nothing is dropped, nobody
  touches. Where there is no input method, `text` is made of the keys.
- Each gamepad that was told of is gone (6.8); one of the other place is told of as it was here.
- Where no frame can be drawn ahead there (3.10), one that is waits until the one before it was shown, and its `shown` is the answer to it alone.
- Where a picture's memory is read for as long as it is shown there (3.11), the provider shows a copy of its own, and gives the program's back as it did.
  What is seen first may be a picture half drawn, where the program draws in that memory as it comes there; its frame follows.

3.10 **A frame ahead.** A program that moves something draws one frame for each `shown`, and what a person does meanwhile would be seen only after the
answer to the frame that is under way. Where the part `ahead` is there, the program may draw **one** more frame of a surface while one is not
answered. It takes the place of that one (openhal §6.26): it says what is other than in the earlier one, whether a person saw that or not, and it
is shown as soon as that can be. Its `shown` is the answer to both, also with the time 0. `shown` of the earlier one leaves it to be answered. A third
before either is answered does not fit (2.4). Who draws ahead has a third memory, since each is the program's again only once a later frame was shown, or
a second where 3.11 holds.
It is for what a person did: what moves by itself keeps the pace of `shown`. [SURFACE-AHEAD]

3.11 **A memory that is given back.** Where the part `returns` is there, the memory of a frame is the program's again with the `shown` that answers it,
also with the time 0, and the next picture is drawn in it, no more than what is other (openhal §6.27). What the `shown` of a later frame answers
(3.10) is given back with that one. The provider has read what it needs before it says so. It may read the memory of the last frame once more where its
system lost what it had, and takes what is there. Who knows nothing of this part waits for a later frame, as in 3.8. [SURFACE-RETURNS]

## 4. The border

4.1 A window's border --- its title, its edges, its buttons --- is the provider's, unless the program says
otherwise in `open` and the part `border` is there. `state` says whose it is. [SURFACE-BORDER]

4.2 Who draws the border itself says what is where: `areas` names rectangles that move the window,
change its size at an edge, put it away, maximise it or close it, by the numbers of openhal §6.7. What a person does there is
the provider's to do, as with a border of its own, and the program is told nothing of it. `menu` shows the system's menu of the
window. So nothing is asked for while a person moves a window, however far away the program is.

## 5. A person's act

5.1 What a person presses has a number, its **act**: a key, a button, a finger, a pen, when it goes down and when it is let go. It
is told only to the surface it was meant for, and is never 0. [SURFACE-ACT]

5.2 It counts for five seconds, and as long as what was pressed is held, for that program alone. What follows
needs one that counts, and is otherwise not done:

| What | Message |
|---|---|
| have what the clipboard holds | `ask` |
| put something there | `offer` |
| come before the others, take all of the screen | `become` |
| hold the pointer, or the keys | `hold` |
| begin to drag | `drag`, while it is held |
| have a person choose files | `pick` |
| the system's menu | `menu` |

So a program behind the others takes nobody's place, and reads nothing that was copied in another; and a person who pastes
is not asked whether they mean it. [SURFACE-SHOWN-ACT]

5.3 A provider may be told that its program is **confined**. The border is then its own, with the name of where the
program runs in it, which the program cannot take away; one that takes all of the screen is named there for some
seconds; and the clipboard is given for an act that pastes and for no other (8.4). [SURFACE-CONFINED]

## 6. The pointer, keys, touches and pens

6.1 Keys go to the surface that is typed to, and to no other. When it is no longer, what was held is let go by a
message of its own. [SURFACE-KEYS]

6.2 A key says three things: `code`, its place, by openhal's number; `symbol`, what is there on the person's keyboard with
Shift and AltGr as they are, as an X11 keysym, or 0; and the modifiers in effect: 1 Shift, 2 Ctrl, 4 Alt, 8 Super (Command, the
Windows key), 16 AltGr, 32 Caps, 64 Num. A key that is held comes again as `repeated`, with no act. **What a
person writes is not here** but in §7: no character is made of a key by a program that has the part `text`.

6.3 A place is in 256ths of a logical pixel from the surface's top left, in two's complement. `pointer` says that it comes, moves, presses,
lets go or leaves; while a button is held it stays with the surface it was pressed on. A button is named by openhal's number. `wheel` is in
120ths of a notch, to the right and down. [SURFACE-POINTER]

6.4 A pointer comes to the topmost surface at its place that takes it (3.1, 3.6).

6.5 The pointer is drawn by the provider: moving it needs no frame. `cursor` says which: one of CSS's names --- `default`, `text`,
`pointer`, `grab`, `grabbing`, `move`, `ew-resize`, `ns-resize`, `nwse-resize`, `nesw-resize`, `crosshair`, `wait`, `progress`,
`not-allowed`, `help`, `none` --- or a picture and its hot spot, at most 256 on a side. Another name is the nearest of these.

6.6 `hold` keeps the pointer where it is: it is not drawn, and `moved` tells how far it would have gone. Or it keeps the keys from the
system, whose own combinations come to the program. `state` says whether it is so. A provider keeps a combination of its own by which a
person always lets go. [SURFACE-HOLD]

6.7 `touch` and `pen` tell of each finger by its number and of a pen with its pressure (0 to 65535), its tilt in
degrees, and what of it is down: 1 the tip, 2 and 4 its buttons, 8 that it is the other end. A finger that `leaves` was not meant, and undoes what it began. Where
these parts are not there, a finger and a pen are the pointer.

6.8 **A gamepad is the surface's that is typed to.** A program says by `plays` that it wants them, and is told of none until it does.
`pad` tells of one once a person pressed a button of it at a surface of the program, so that no program learns what else is connected: its
number, which no other has in the conversation, its name, and its axes with their range. `pad` says when one is gone as well. A program that wants them no
longer is told that each is gone, and where it wants them again a press makes each known anew. [SURFACE-GAMEPAD]

- `played` gives what happened to one at one time, as openhal's events (openhal §6.10, §6.11): a button by its place, 1 down and 0 up, and an axis. A
  stick and the cross rest at 0, in the middle of their range, and a trigger at 0, where its range begins.
- Of an axis that moved again before the program was told, where it is now is enough. Each press and each letting go is told, in their order.
- What is pressed has its act (5.1), the press that made the gamepad known as any other.
- Where the surface is typed to no longer, what was held is let go and every axis rests, by a message of its own (6.1). The first `played` of a gamepad, and the
  first after that, say how each axis stands. A button that was down already when the surface came to be typed to is told of when it is pressed again.
- A provider keeps the button that is the system's, and may keep others while it shows something of its own.

6.9 `shake` shakes one, and the next takes its place. It lasts five seconds at most, whatever it says, and ends where the surface is typed to no longer. A
gamepad that cannot does nothing. [SURFACE-SHAKE]

## 7. Text

7.1 `typing` says that text is wanted, where on the surface it stands, and what it is for: 0 text, 1 a secret, 2 a number, 3
an address, 4 many lines. `text` gives what was typed; or what is being composed, with the part of it that is chosen, in bytes,
which stands until the next `text`. Nothing is composed where nothing is wanted. What is a secret is
neither learned nor shown while it is composed. [SURFACE-TEXT]

7.2 A text longer than a message comes in several.

## 8. What passes between programs

8.1 The clipboard and a drag are one thing: one side says of which types it has something, the other asks for
one of them, and only then is it given. A type is one of MIME's. An offer has a number of its side's
choosing, and holds until the next of its place; one of no types says that there is nothing any more. [SURFACE-TRANSFER]

8.2 **Files are given as files.** What is offered as `text/uri-list` is answered by `files`: the last part of each name, and a handle upon it,
only to be read. A program that sees nothing of a person's directories has these files and not what lies beside them.
Everything else is answered by `give`, with a file that has no name and holds it, or with none. [SURFACE-FILES]

8.3 A surface that is typed to is told what the clipboard holds, by its types, and again when that changes. To have it a program
shows an act (5.2), and to `offer` something itself as well. It is asked for what it offered whenever somebody pastes it.

8.4 A provider whose program is confined gives what the clipboard holds for an act that pastes: Ctrl or Super with V, or Shift
with Insert. A program that pastes otherwise, by a menu of its own, is given it where the person says yes to the provider.
[SURFACE-PASTE]

8.5 Something that a person drags over a surface is told by `offer` with its place (6.3), again as it moves, and at the end with `dropped`,
or with no types where it went away. Before it is dropped nothing of it is given. [SURFACE-DROP]

8.6 `drag` begins one, with a picture that goes along; `dragged` says where it ended: taken, or not.

8.7 **A person chooses files, and the program has those alone.** `pick` asks for it, for a surface, with an act (5.2) and
under a number from 2^63 on, which no offer has: a file to open or several, with a title and the endings that are meant. The provider shows
what a person chooses in, over that surface, and says there in words of its own who asks; the title is the program's, of one line and of a
length the provider bounds. The program sees nothing of it. Every `pick` is answered once, by `files` under its number (8.2): with what was chosen, or with
none where the person chose none, the act does not count, another `pick` of that surface is not answered yet, or the surface goes, here or
to another place (3.9). Nothing says where the files lie. The endings are a help for the person; a program looks at what it is given. [SURFACE-PICK]

8.8 `pick` asks for a directory too, and for a name to save under; the handle is then upon the place itself. That of a directory is
only to be read, with what lies in it. That of a name is to be written, and upon the file of that name: one that was there keeps what it holds until the program
writes, and a program that has written sets its length. These two are a part of their own, `save`: a provider states it where such a handle can be used where the
program runs, and answers by none without it, or where that holds for a directory alone and one is asked for. A name to begin with is one
name: what is before its last separator is not taken. [SURFACE-SAVE]

8.9 Not settled: a file that is saved is written in its place, and one that is broken off in the middle is half of each. That a program says when it is
done, and the provider then puts the new one in the place of the old, needs a message more.

## 9. How the person has it

9.1 `looks` says whether the person has their system light or dark, wants less motion, and which colour they chose for what
stands out, each where it is known, and again when it changes. What is not known is for the program to decide. [SURFACE-LOOKS]

## 10. Over a stream

10.1 Where two sides share no memory and pass no handles --- over a network, or through a machine's channel --- the same messages go over a
stream of bytes. Each is preceded by its length in 32 bits. `memory`, `forget`, `files` and `reader` are not said there, and
a program offers no `text/uri-list` there: the names would be of another device. Nor does a provider, unless it has the part `far`.

10.2 What a message would have in memory or in a file follows it, preceded by the length of what follows in 32 bits: the rows of a
picture without gaps, of a frame those of each changed rectangle in turn; or what is given. Where that is shorter
than what it stands for it is one block of LZ4; it is never longer. At most 2^28 bytes belong to a message.

What follows is there where the provider has the part `far`.

10.3 **Frames under way.** Whoever says the frames need not wait for `shown` before the next of a surface. Each says what is other than in the
one before it, whether a person saw that or not; the first of a size (3.2) is whole. The provider shows the newest that is whole, and says `shown` of that one, which is
the answer for all before it. How many are under way is for who says them to judge, by how long one waits before it goes: no longer than
until the next picture of the screen. What would wait longer is left out before it is said, and the next has what it had. [SURFACE-FAR]

10.4 `shifted` says, before a frame, that what lay in a rectangle of the picture lies at another place now: what a person scrolls. It holds for the picture
before that frame, and of several each for what the one before it made. What was there stays, where nothing lies upon it. [SURFACE-SHIFTED]

10.5 `file` gives a file in the place of `files`: the last part of its name, and what it holds. Directories are not given, and no
file of more than 10.2 lets. Where none is left, one without a name says so. A handle upon
a place is not given at all, and a provider does not state the part `save` here. [SURFACE-FILE]

10.6 A stream that ends without `ended` has broken, and another may take its place between the same two, for as long as the provider keeps what it
shows. The provider says `hello` again, and the program `open`s and `pop`s its surfaces again under the numbers they had: each is the
one that was there, and its `state` is said. What is not opened again within ten seconds goes. While there is no stream a surface shows its last picture,
as one that is not typed to, and takes nothing. [SURFACE-AGAIN]

## 11. The messages

Written as openhal's (§3.11), whose messages 1 to 7 are said here as well; numbers from 256 to 319 are opensal's. *P* is from the
provider, *U* from the program. Every number of a rectangle is its left, top, width and height.

| No. | Message | From | Fields |
|---|---|---|---|
| 256 | open | U | surface u32, of u32 (0: none), modal u8, bordered u8, title string, name string (the program's, by which a desktop knows its windows), width u32, height u32 |
| 257 | pop | U | surface u32, of u32, rectangle u32 u32 u32 u32 (left and top two's complement), side u32 (0 below, 1 above, 2 right, 3 left), takes u32 (0 nothing, 1 the pointer, 2 the keys as well), width u32, height u32 |
| 258 | shut | U | surface u32 |
| 259 | state | P | surface u32, size u32, width u32, height u32, wide u32, high u32, density u32, flags u32 (3.4), refresh u32 |
| 260 | frame | U | surface u32, number u64, size u32, memory u32, offset u64, stride u32, width u32, height u32, changed list of u32, four a rectangle |
| 261 | shown | P | surface u32, number u64, when u64 |
| 262 | title | U | surface u32, title string |
| 263 | icon | U | surface u32, memory u32 (0: none), offset u64, side u32 |
| 264 | limits | U | surface u32, least width, height u32 u32, most width, height u32 u32 |
| 265 | resize | U | surface u32, width u32, height u32 |
| 266 | become | U | surface u32, as u32 (3.5), act u64 |
| 267 | asked | P | surface u32 |
| 268 | stay | U | surface u32 |
| 269 | areas | U | surface u32, areas list of u32, five each: what, then a rectangle |
| 270 | menu | U | surface u32, x u32, y u32, act u64 |
| 271 | cursor | U | surface u32, name string, memory u32 (0: none), offset u64, width u32, height u32, hot x u32, hot y u32 |
| 272 | hold | U | surface u32, pointer u8, keys u8, act u64 |
| 273 | key | P | surface u32, act u64, when u64, press u32 (0 up, 1 down, 2 repeated), code u32, symbol u32, modifiers u32 |
| 274 | pointer | P | surface u32, act u64, when u64, does u32 (0 comes, 1 moves, 2 presses, 3 lets go, 4 leaves), x u32, y u32, button u32, modifiers u32 |
| 275 | wheel | P | surface u32, when u64, x u32, y u32, right u32, down u32, modifiers u32 |
| 276 | moved | P | surface u32, when u64, right u32, down u32 |
| 277 | touch | P | surface u32, act u64, when u64, does u32 (as the pointer), finger u32, x u32, y u32, pressure u32 |
| 278 | pen | P | surface u32, act u64, when u64, does u32, x u32, y u32, pressure u32, tilt x u32, tilt y u32 (two's complement), flags u32 (6.7) |
| 279 | typing | U | surface u32, wanted u8, rectangle u32 u32 u32 u32, purpose u32 (7.1) |
| 280 | text | P | surface u32, typed u8, text string, begin u32, end u32 |
| 281 | offer | P, U | place u32 (0 clipboard, 1 over a surface), number u64, surface u32, x u32, y u32, dropped u8, act u64, types list of strings |
| 282 | ask | P, U | number u64, type string, act u64 |
| 283 | give (+ file, where there is one) | P, U | number u64, type string, there u8, bytes u64 |
| 284 | files (+ one handle each) | P | number u64, names list of strings, more u8 |
| 285 | drag | U | number u64, surface u32, act u64, types list of strings, memory u32 (0: none), offset u64, width u32, height u32, hot x u32, hot y u32 |
| 286 | dragged | P | number u64, taken u8 |
| 287 | looks | P | dark u32, still u32 (each: 0 not known, 1 no, 2 yes), accent u32 (opaque ARGB, or 0) |
| 288 | speaks | U | protocol string (empty: it speaks none any more), surface u32 (0: the program as a whole), node string |
| 289 | reader (+ a connection) | P | number u64, protocol string, who string, most u32 (13.3) |
| 290 | shifted | U | surface u32, rectangle u32 u32 u32 u32, x u32, y u32 (device pixels: where it lies now) (10.4) |
| 291 | file | P | number u64, name string (empty: none), more u8, bytes u64 (10.5) |
| 292 | pick | U | number u64, surface u32, act u64, what u32 (0 a file, 1 files, 2 a directory, 3 to save), title string, name string, endings list of strings |
| 293 | plays | U | wanted u8 |
| 294 | pad | P | pad u32 (not 0), there u8, name string, axes list of u32, three each: code, least, most |
| 295 | played | P | surface u32, pad u32, act u64, when u64, events list of u64 (as of openhal's `report`) |
| 296 | shake | U | pad u32, strong u32, weak u32 (0 to 65535), milliseconds u32 |

## 12. Conformance

12.1 An implementation of a provider conforms when the suite in `tests/cts` holds: its harness speaks as a program does, and
does what a person would. The parts that are not stated are not asked about.

12.2 A program conforms when it says nothing of a part that is not there, draws one frame at a time and at most one ahead (3.10), and leaves a picture's memory
alone until a later one was shown, or its own where that gives it back (3.11).

## 13. The program's subject

13.1 Beside its picture a program has a **subject**: what is there, what each thing means, and what can be done with it. Who cannot see the
picture needs it, and so does an agent. opensal says nothing of its content: it brings the two together, and they speak a protocol
of another specification's, such as `openmui.tree@0.1`.

13.2 `speaks` says that the program has a subject and by which protocol, and of which node of it a surface is the picture. It is said once
for each, and again where that is another; it promises nothing to do. A program that is read by nobody does nothing for this
part. [SURFACE-SUBJECT]

13.3 `reader` gives the program one end of a new connection of openkal's that carries messages; at the other is one who reads. The provider says
who that is, as openas writes an actor, and the most they may do, by openas's effects: 0 read, 1 what can be taken back, 2 what cannot,
3 what reaches beyond the program. A reader does not say either itself, and the program lets them do no more. What passes on
the connection is the protocol's, and nobody else's: no provider reads it. [SURFACE-SUBJECT]

13.4 Who may read is the provider's to decide, before it says `reader`. The right ends with the connection, which either side may end, and
the provider ends it when the right is taken back. A provider brings nobody to a program that said nothing (13.2). [SURFACE-SUBJECT]

13.5 A subject names the frame (3.8) its state was drawn in, where its protocol has a place for that, so that one who points at a picture and one
who reads mean the same moment.

13.6 Where no handles pass (10.1) this part is not there.

## 14. What changed

| Version | What |
|---|---|
| 0.8.7 | the part `ahead` (3.10): one more frame before the last one was shown, so that what a person does is seen at once while something moves. The part `returns` (3.11): one memory for a picture in the place of two. No message is new or other than it was |
| 0.8.6 | the part `gamepad` (6.8, 6.9): what a person does with a gamepad is told to the surface that is typed to. No other message is new or other than it was |
| 0.8.5 | the parts `pick` and `save` (8.7, 8.8): a person chooses files for a program, which has those and nothing that says where they lie. No other message is new or other than it was |
| 0.8.3 | the part `far` (10.3 to 10.6), for a program that is shown on another device: frames under way, `shifted`, `file`, and a stream that takes the place of another. Where no stream is, nothing is new |
| 0.8.2 | a program may be shown elsewhere while it runs (3.9). No message is new or other than it was |
| 0.8.1 | the part `subject` (§13), in the place of the name `accessibility`, which was kept and never said. What a program of 0.8 says and hears is the same |
| 0.8 | written anew, and not to be used with 0.7: several surfaces of a program, openhal's conversation in the place of a stream of bytes, sizes with numbers, a person's act shown for what matters, popups, the program's own border, touches and pens, the clipboard and dragging as one thing, files as files. Which displays a desktop has, and the list of its programs and windows, are taken out (1.3) |
| up to 0.7 | one surface, a whole desktop's, over a stream of bytes |
