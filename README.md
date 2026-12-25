# Rakshith Shetty

A kolam that computes.

Every dot is a cell of Conway's Game of Life. A flower is a living cell: a frangipani when it is new, a marigold
once it has lasted three steps. The line turns back wherever life meets none. Life is Turing complete, and the floor has no edge: the page
shows 221 dots of it and keeps computing past them, limited only by memory.

The rule is a circuit. `circuit/life.v` is synthesized to gates, and when the page opens
smtc, a timing compiler, reads them and checks its formula against gate simulation on
all 512 cases.

Touch the floor to plant, eight reflections at a time. With a mouse, hold and drag to draw; time waits until you let go.

```sh
make            # page.wasm
make test       # the rule, a glider gun and the line, natively
make paintings  # the garden and the ground, again; after changing the words
make serve      # http://localhost:8080
```

- `src/life.cc` reads the rule and takes a step.
- `src/kolam.cc` lays the dots and bends the line around them.
- `src/flower.cc` paints the flowers.
- `src/meadow.cc` paints the garden below, a plant at a time with a bristle brush.
- `src/soil.cc` paints what the garden stands in: earth, a boat nobody can explain, the roots that grow through it as you scroll, and water at the core.
- `src/creatures.cc` paints whoever lives there in a few poses, and says where each one is at any time.
- `src/oil.cc` paints each picture over again in oils, stroke by stroke, with light on the ridges.
- `src/easel.h` is the brush they share.
- `src/page.cc` keeps time and draws every pixel of the field.
- `wasm/` is the small libc and stream shim that let smtc build unmodified, with no imports.
- `index.html` has the only JavaScript: wasm cannot reach the page without it.
- `paintings/` holds the garden and the ground as pictures, one per width of screen, and the script that paints them.
- `covers/` holds book covers from Open Library.
- `resume.pdf` is the résumé without the phone number.

The build needs `clang++-20`, `wasm-ld-20`, an LLVM checkout for libc++ (`make LLVM=...`) and smtc (`make SMTC=...`).
Changing `life.v` also needs Yosys; `make paintings` needs Chrome and Node.
