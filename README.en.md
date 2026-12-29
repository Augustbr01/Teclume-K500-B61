# Teclume K500-B61

[Português](README.md) | **English**

Lights and keys for the **Machenike K500-B61** keyboard. A free Windows app that controls the lights live, changes what the keys do and keeps it all in profiles. The app itself is available in English, Portuguese and Spanish.

![Effects page, with the keyboard drawn and its lights live](docs/en/effects.png)

> [!WARNING]
> **The lights are only for the K500-B61.** Different keyboards share the same USB code (258A:0049), and some have stopped working after wrong commands from other programs. The first time it opens, the app asks for your model. If you are not sure, answer "No, or not sure".
>
> So far it has been tested on **a single keyboard**, with internal version 1.01, on Windows 11. Use it at your own risk: there is no warranty.
>
> This is an independent project, not connected to Machenike.

## What it does

**Lights**
- 16 effects: copy the screen, follow the music, album colors, PC usage, fire, rain, aurora and more
- The cover colors of the album that is playing, in any effect with a palette
- One effect with sound and another for when nothing is playing, switched automatically
- Reactions when you type, and a separate light for each key
- Volume bar and focus timer on the number row
- Different lights for each program

![No sound tab, with the effect for when nothing is playing](docs/en/no-sound.png)

**Keys**
- Combos: hold Caps Lock, for example, and I J K L become arrow keys
- Different actions for a tap, a hold or two taps
- Shortcuts, saved texts, macros, opening sites and programs
- Volume of a single program and a microphone button
- An on-screen guide that shows what each key does while a combo is active and lights up, live, the ones you press

**Profiles**
- Up to 8 profiles, each with its own effect, per-key lights, remapped keys and macros
- Switch from the menu, with a key, from the icon next to the clock or with Ctrl + Alt + Shift + 1 to 8

![Profiles page](docs/en/profiles.png)

![Key presets](docs/en/presets.png)

![On-screen guide with Caps Lock held](docs/en/guide.png)

## Install

1. Download the newest `.zip` file from [Releases](../../releases).
2. Extract it to a folder of your own, such as Documents. Your settings are kept in that same folder.
3. Close the official keyboard software and open `Teclume K500-B61.exe`.
4. Confirm your keyboard model.

The app starts in the language of your Windows. If that is not Portuguese or Spanish, it starts in English. To change it, click the globe at the top of **Settings**.

The app is not digitally signed, so Windows may show a warning when you open it. Download it only from here. If you would rather not trust the ready-made file, build it yourself.

Key remapping starts turned off. Closing the window leaves the app next to the clock. To close it completely, right-click the icon and choose **Quit**.

**To remove it:** turn off **Start with Windows** in Settings, quit the app and delete the folder.

## Good to know

- **Emergency:** press Esc five times in a row and all key remapping turns off.
- **The FN key cannot be changed**, because the keyboard does not tell Windows when it is pressed.
- **Effect without sound:** in **Effects**, open **No sound** and pick one. The button with the waiting time sets what counts as sound: one output, only the Spotify app or any program. If it never switches with "One output", another program may be playing there; use "Only Spotify".
- **Online games: risk of a ban.** Some forbid macros, rapid repeat and even key remapping, and the anti-cheat may notice the app. Check the rules first. In **Per program** you can turn remapping off for a single game; to take no risk, quit Teclume before you play.
- **Microphone:** the button mutes the microphone in Windows, for every program. In "Push to talk" mode, it stays muted after you close the app.
- **Saved texts** are kept unprotected in `teclas.txt` and `perfis.txt`. Do not put passwords in them.

## Safety and privacy

- **Nothing is written to the keyboard.** The app only sends the colors of the music mode, which are temporary: when it closes, the keyboard goes back to its saved effect. The firmware is never touched.
- **Nothing is sent until you confirm the model**, and only after checking that the channel has exactly the expected format.
- **Key remapping happens in Windows** and only works while the app is open.
- **The app does not use the internet** and does not save what you type, except for the macros you record. It never listens to the microphone.

## Build

You need Visual Studio Build Tools 2022 with C++. In PowerShell:

```powershell
& ".\codigo\compilar.bat"
```

The result is `Teclume K500-B61.exe`, in this folder.

### Code folders

The code and its comments are in Portuguese.

- `nucleo`: colors, effects ("modos" in the code), settings and languages
- `entrada`: screen, sound, album cover, keys and PC usage
- `saida`: sending colors to the keyboard, program volume, microphone and startup with Windows
- `mapeador`: key remapping, combos ("camadas" in the code), macros and profiles ("conjuntos" in the code)
- `tela`: window, controls and the on-screen guide
- `conferir*.cpp`: checks that run without opening the window (`--conferir`, `--teclas`, `--perfis`, `--som`, `--silencio`, `--idiomas`, `--cola`, `--foto`, `--testar`, `--ouvir`)

### If you change the code

The only place that sends anything to the keyboard is `codigo/saida/teclado.cpp`. Do not add other commands or remove the model question: that is what protects other people's keyboards.

To fix a translation or add a language, edit `codigo/nucleo/idioma.cpp` and run `--idiomas report.txt`. It goes through every page and lists texts that are not translated or do not fit.

## License

[MIT](LICENSE). You may use, change and share it, with no warranty.
