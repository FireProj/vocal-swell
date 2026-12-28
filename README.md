# Vocal Swell

Plugin VST3 per reverse reverb / vocal swell (FL Studio, Windows e Mac).

## Installazione (Windows)

1. GitHub → **Actions** → ultima build verde → scarica `VocalSwell-Windows-VST3`.
2. Estrai lo zip e copia la cartella `Vocal Swell.vst3` in `C:\Program Files\Common Files\VST3`.
3. FL Studio → Options → Manage plugins → **Find installed plugins**.

## Installazione (Mac)

1. GitHub → **Actions** → ultima build verde → scarica `VocalSwell-Mac` ed estrai entrambi gli zip.
2. Copia `Vocal Swell.vst3` in `/Library/Audio/Plug-Ins/VST3` e `Vocal Swell.component` in `/Library/Audio/Plug-Ins/Components` (basta uno dei due formati).
3. Il plugin non è firmato con un certificato Apple. Nel Terminale togli il blocco:

       sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/Vocal Swell.vst3" "/Library/Audio/Plug-Ins/Components/Vocal Swell.component"

4. FL Studio → Options → Manage plugins → **Find installed plugins**.

## Uso

1. **Record**, fai suonare la frase, **Stop**.
2. Scegli la durata con **Swell** (trascina su/giù).
3. **Listen** (o un clic sull'onda viola) ascolta lo swell; **Loop** lo ripete; **Dry** fa ascoltare la voce registrata.
4. **Gate** e **Depth** spezzano lo swell a tempo (anche nel WAV); **Mix** regola solo il bilanciamento durante l'ascolto.
5. Trascina l'onda viola nella playlist, con la fine sull'attacco della voce. I WAV restano in `Documenti\Vocal Swell`.

## Stato

- [x] Base del progetto e build Windows
- [x] Cattura audio e forma d'onda
- [x] Reverse reverb, Swell a tempo e Listen
- [x] Loop, Dry, trascinamento WAV
- [x] Mix e Gate/Tremolo
- [x] Ottimizzazione e grafica
- [x] Mac (VST3/AU)

## Font

Oswald, Inter e JetBrains Mono (ridotti ai caratteri latini), licenza SIL OFL: vedi `assets/`.
