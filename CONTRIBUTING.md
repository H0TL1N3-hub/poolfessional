# Contributing

Bug reports, translations and code are welcome, in English or Portuguese.

## Report a problem

Open an issue with the bug form and attach `plugins\Poolfessional.log`.

## Fix a translation

The texts are in `src/languages.h`, one block per language, and the ones of the page itself (Yes, No, Back...) in `src/shared_menu.h`. Keep the order of the texts, save the file as UTF-8 and keep the card texts short: they shrink when they do not fit. If you change a pool word, say where it is used that way, and update `docs/translations.md`.

## Change the code

1. Run `build.bat`. Every test must pass.
2. Add a test in `test/test.cpp` when you change what the mod does.
3. Try it in a real match, and say in the pull request what you tested and on which game build.
4. Keep each pull request to one subject.

What depends on the game build belongs in `src/game_addresses.h`. Never remove the build check or the check of the first bytes of a function, and never write to the memory of the game's scripts. `src/shared_menu.h` is the same file in every mod that uses it: do not change it here alone.

Do not send game files, or code whose licence does not allow it. What you contribute is released under the [MIT licence](LICENSE).
