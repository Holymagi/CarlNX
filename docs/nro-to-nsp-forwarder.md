# Local NRO-to-NSP forwarder (optional)

A forwarder is a small title on the HOME Menu that starts `sdmc:/switch/CarlNX/gta_sa.nro`. It is a shortcut: it holds
no game files and no copy of CarlNX. **You don't need one to play.** The supported way to start CarlNX is Title Takeover
(hold **`R`** while launching an installed title, then pick CarlNX in the Homebrew Menu).

> [!IMPORTANT]
> - **Build it yourself, for your own console.** CarlNX doesn't distribute forwarder `.nsp` files, `prod.keys`,
>   firmware, signature patches or links to them. Requests for any of these are closed.
> - **Never share your keys or the `.nsp` you build.**
> - **Unofficial and at your own risk.** Installing a self-built title needs a console already set up to accept one, and
>   carries a ban risk if that console goes online. CarlNX can't help with that setup.

## Do I need a forwarder?

| I want to... | Forwarder needed? |
| :--- | :---: |
| Play CarlNX | No, use Title Takeover |
| See FPS and resolution in SaltyNX / Status Monitor | **No**, `gta_sa.nro` reports them itself (SaltyNX 0.7.0 or later, [opt-in](#saltynx-overlay-opt-in)) |
| Start CarlNX from its own HOME Menu icon | Yes |

## Full memory is required

CarlNX needs the memory an **application** gets. **Applet Mode (Album) is not supported**, and a forwarder doesn't change
that: it has to be built as a normal application title. One that runs as an applet, or that only opens the Homebrew Menu
from the Album, won't work.

## Before you start

- CarlNX already boots through Title Takeover. Fix any problem there first; a forwarder won't solve it.
- `gta_sa.nro` is at `sdmc:/switch/CarlNX/gta_sa.nro`. The game folder is fixed, so don't rename or move it.
- You have keys dumped from **your own** console, and a forwarder builder you trust that runs **offline on your PC**.
  Don't use websites that ask you to upload keys.

## Steps

1. In your builder, choose the option for an **NRO forwarder**, not a RetroArch or ROM forwarder.
2. Fill in:

   | Field | Value |
   | :--- | :--- |
   | NRO path | `/switch/CarlNX/gta_sa.nro` (some builders want the `sdmc:` prefix) |
   | Arguments | Leave empty |
   | Title / author | Anything, for example `CarlNX` |
   | Icon | Your own 256x256 `.jpg`, or [`port/switch/icon.jpg`](../port/switch/icon.jpg) |
   | Title ID | A unique one, not used by any installed game |

3. Point the builder at your own key file and build the `.nsp` on your PC.
4. Install it on the same console, then start it from the HOME Menu.
5. Open `sdmc:/switch/CarlNX/user/carlnx.log` and find the `[Boot]` line. **`applet_type=0`** means CarlNX is running as
   an application, with full memory. Any other value means the forwarder isn't set up correctly.

Updating CarlNX only means replacing `gta_sa.nro`. The forwarder stays the same while the path does.

## Troubleshooting

| Problem | Check |
| :--- | :--- |
| The title opens, then closes or shows an error | The NRO path, and that CarlNX boots through Title Takeover |
| `applet_type` isn't `0`, or memory runs out | Rebuild it as an application title |
| The title won't install or start at all | Your console's setup or the builder, not CarlNX |
| No FPS in Status Monitor | SaltyNX 0.7.0 or later is running, and `SaltyNXOverlay=1` in `settings.ini` ([opt-in](#saltynx-overlay-opt-in)) |
| Black screen with SaltyNX installed | [SaltyNX overlay](#saltynx-overlay-opt-in) below |
| "Game files missing or empty" screen | Copy the listed files again from your PC v1.0 game |

### SaltyNX overlay (opt-in)

Since v0.8.1, FPS reporting to SaltyNX is **off by default**. To turn it on, set `SaltyNXOverlay=1` in
`sdmc:/switch/CarlNX/user/settings.ini`. A `settings.ini` made by v0.8.0 or earlier may still have `1`.

If you get a black screen on a recent HOS version:

1. Keep `SaltyNXOverlay=0`. CarlNX then doesn't contact SaltyNX at all.
2. SaltyNX still loads itself into running titles, whatever that setting says. To stop it, add a line to
   `sdmc:/SaltySD/exceptions.txt` with `X` followed by the title ID CarlNX runs under, for example `X0100000000001234`:
   your forwarder's title ID, or with Title Takeover the ID of the title you hold **`R`** on (that title then runs
   without SaltyNX too). Restart the console afterwards.

Before reporting a bug, reproduce it through Title Takeover and attach that `carlnx.log`.
