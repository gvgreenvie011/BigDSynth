# BigDSynth — by Green View

Sintetizador **West Coast / G-funk** em formato de instrumento (VST3, AU e Standalone).
Focado em dois mundos: **BASS** (graves) e **SYNTH** (leads, pads, teclas).
Todos os timbres saem **crus (secos)**; a ambiência (Drive, Chorus, Delay, Reverb) é opcional.

![BigDSynth](Docs/ui_bass.png)

## Como usar

- **BASS | SYNTH** (topo): troca a categoria de timbres. Cada modo lembra o último preset escolhido.
- **◀ ▶ e nome do preset**: navega pelos timbres. Clicar no nome abre a lista completa.
- **Teclado**: a faixa destacada em verde mostra onde o modo atual "mora"
  (BASS: C1–F#3 · SYNTH: G3–C7). Você pode tocar em qualquer lugar; a faixa é um guia.
- **Duplo clique** em qualquer knob volta ao valor padrão. Passe o mouse/arraste para ver o valor.
- **Pitch (roda de pitch)**: curva a nota suavemente. A faixa é ajustada no knob **BEND** (1 a 12 semitons, padrão 2) e é mantida ao trocar de preset.
- **Mod (roda de modulação)**: adiciona vibrato imediato, somado ao vibrato do preset.
- **MONO**: liga/desliga o modo monofônico (com glide/legato). Leads e graves vêm em mono; pads e teclas em poly.

| Painel | Knobs |
|---|---|
| OSCILLATOR | Wave (Sine → Triangle → Saw → Square), Sub, Detune, Glide |
| FILTER | Cutoff, Reso, Env Amt, Talk (filtro de vogal, estilo talkbox) |
| ENVELOPE | Attack, Decay, Sustain, Release |
| CHARACTER | Vibrato, Vib Rate, Octave, Bend, Volume |
| AMBIENCE · FX | Drive, Chorus, Delay, Time, Reverb, Size |

Parâmetros extras (automação na DAW): Pulse Width, Osc 2 Level/Semitones, FM Amount/Ratio, Noise,
Key Track, envelope do filtro (A/D/S/R), Vibrato Delay, Delay Feedback, Preset Level.

## Presets (nomes de lugares da Califórnia)

**BASS:** Crenshaw (SUB) · Sunset Strip (SAW) · Venice Beach (SQUARE) · Long Beach (FUNK) ·
Whittier Blvd (DRIVE) · Pacific Coast Hwy (SMOOTH) · Palm Springs (PLUCK) · Death Valley (SLIDE) ·
Mulholland Drive (OCTAVE) · Alcatraz (DARK) · Inglewood (GROWL) · Joshua Tree (808)

**SYNTH:** Hollywood Hills (LEAD) · Malibu (LEAD) · Griffith Park (TALK) · Rodeo Drive (HOOK) ·
Golden Gate (BRASS) · Big Sur (STRINGS) · Lake Tahoe (PAD) · Sierra Nevada (PAD) ·
Laguna Beach (KEYS) · Lombard Street (BELL) · Melrose (STAB) · Bay Bridge (FX)

Os presets ficam em `Source/Presets.cpp` — cada um lista só os parâmetros que mudam do padrão.

## Como compilar

Requisitos: **CMake 3.22+** e um compilador C++17. O JUCE 8.0.4 é baixado automaticamente
(ou coloque uma cópia na pasta `JUCE/`).

**Windows** (Visual Studio 2022 com "Desenvolvimento para desktop com C++"):

```bash
cmake -B build -G "Visual Studio 17 2022"
```

```bash
cmake --build build --config Release
```

O plugin fica em `build/BigDSynth_artefacts/Release/VST3/BigDSynth.vst3` —
copie para `C:\Program Files\Common Files\VST3\`.

**macOS** (Xcode instalado):

```bash
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

```bash
cmake --build build --config Release
```

Copie `BigDSynth.vst3` para `~/Library/Audio/Plug-Ins/VST3/` e
`BigDSynth.component` (AU) para `~/Library/Audio/Plug-Ins/Components/`.

**Sem compilar na sua máquina:** suba esta pasta para um repositório no GitHub. O workflow
`.github/workflows/build.yml` gera automaticamente as versões Windows e macOS
(aba **Actions** → último build → **Artifacts**).

> Para distribuir no Mac sem aviso de segurança, o plugin precisa ser assinado e notarizado
> com uma conta Apple Developer.

## Teste offline

```bash
cmake -B build-test -DBIGD_BUILD_TESTS=ON
```

```bash
cmake --build build-test --target BigDRenderTest --config Release
```

O teste renderiza todos os presets em WAV, verifica NaN/clipping/silêncio e a restauração do estado.

## Licenças

Fontes Montserrat e Inter: SIL Open Font License 1.1 (`Resources/FONTS-LICENSE.txt`) —
mantenha esse arquivo junto ao plugin ao distribuir.
JUCE 8: licença AGPLv3 ou licença comercial JUCE — para vender o plugin com código fechado,
verifique o plano de licença JUCE adequado.
