# Practice Suite v4.0 (Geode v6.0.0 / GD 2.2091)

Bola flotante (arrastrable) que abre el menu del mod. Toca la bola para abrirlo;
las flechas de arriba cambian de pagina. Todo en ingles por defecto; idioma en
General > Language.

## Menu

12 pestanas a la izquierda. Si una pestana tiene muchas opciones, usa las flechas `<` `>` de arriba a la
derecha del panel. En General puedes cambiar idioma, tema y color. La pestana **Search** filtra opciones por
nombre (el texto se escribe en los ajustes de Geode, boton "Edit").

## Labels personalizados

Pestana Labels: activa un label, elige su posicion y edita el texto en los ajustes de Geode
(Label N text). Variables: `{fps} {cps} {maxcps} {clicks} {attempt} {percent} {time} {frame} {accuracy} {deaths} {speed} {level} {bot}`.
`\n` = salto de linea.

## Replay bot (experimental)

Pestana Bot: pon Mode en **Record**, juega, y al terminar el nivel o salir se guarda el macro de esa ranura.
Luego pon **Replay** y entra al nivel: el bot repite los clicks. Funciona mejor sin cambiar la velocidad ni los FPS
entre grabar y reproducir. Reproducir cuenta como truco (Modo seguro).

## Imagenes en el HUD

1. Abre el menu > pestana "Images": arriba sale la **ruta exacta** de la carpeta `images`.
2. Copia ahi tus PNG (con transparencia).
3. En el menu elige el archivo con las flechas, activa la imagen y elige posicion / escala / opacidad / desplazamiento.

## Actualizar el repo desde Termux

```bash
cd ~/practice-hud
rm -rf src resources
unzip -o ~/storage/downloads/practice-hud-v4.zip -d .
git add -A
git commit -m "v4.0.0: mas hacks, geode 6.0.0"
git push
gh run watch
```

Cuando termine en verde:

```bash
ID=$(gh run list -L 1 --json databaseId -q '.[0].databaseId')
gh run download $ID -n "Build Output" -D ~/storage/downloads/practice-hud-build-v4
```

Copia `5hut.practice-hud.geode` a la carpeta de mods y reinicia el juego.

**Importante (cambio de ID):** el mod ahora es `5hut.practice-hud` (antes `local.practice-hud`).
Borra el viejo `local.practice-hud.geode` de la carpeta de mods. Los ajustes empiezan de cero y la carpeta
de imagenes pasa a `.../config/5hut.practice-hud/images` (el menu te muestra la ruta exacta).

## Si el build falla

```bash
ID=$(gh run list -L 1 --json databaseId -q '.[0].databaseId')
gh run view $ID --log-failed | tail -n 80 > ~/storage/downloads/error.txt
```
y manda `error.txt`.

## Notas

- Esta version **no se pudo compilar aqui** (sin SDK): puede haber errores de compilacion pequenos; manda el log y se corrigen.
- No incluido (y por que): Internal Recorder/FFmpeg, Physics bypass, Click Between Steps, Click Teleport, Swift Click,
  Show Trajectory, Practice Fix, Smart StartPos, Ball Rotation Bug, Legacy Pulse, Trail Cutting, Vertical Sync y
  keybinds (en el celular no aplican o son muy riesgosos sin poder probar). El StartPos switcher ya viene en el
  menu de pausa de GD 2.2091.
- Si apagas la bola (`Floating ball` en los ajustes de Geode) solo podras cambiar opciones desde ahi.
- **Modo seguro** (activado por defecto): intentos con noclip/speedhack no guardan progreso.
- Los bypass son solo locales. No lo subas al indice oficial de Geode (no acepta mods hechos con IA).
