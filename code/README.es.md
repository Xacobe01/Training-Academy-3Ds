<p align="center">
  <a href="README.md"><img src="../assets/lang-english-off.png" width="150" alt="English"></a>
  <a href="README.es.md"><img src="../assets/lang-espanol-on.png" width="150" alt="Español"></a>
</p>

# El código

Este es el código completo de la versión 1.1, escrito en C con libctru, citro2d y citro3d.

> [!NOTE]
> © 2026 Xacobe01. Licencia: [GPL 3.0](../LICENSE). Puedes usar este código, cambiarlo y compartirlo. Si compartes tu versión, comparte su código con la misma licencia. Cubre también los dibujos y la música. La letra Fredoka conserva su [licencia SIL Open Font](fonts/OFL.txt), y libctru, citro2d y citro3d, las suyas.

| Carpeta | Qué hay |
| --- | --- |
| `source` | La app, en C |
| `art` | Guiones que hacen los dibujos y la música |
| `gfx` | Los dibujos ya hechos |
| `fonts` | La letra y su licencia |
| `catalogo` | El catálogo de ejercicios y sus fichas |
| `textos` | Todos los textos, en español y en inglés |
| `preguntas` | Las preguntas de los minijuegos |
| `romfs` | Lo que va dentro de la app: música, letras e imágenes |
| `web` | La página que abre el móvil para las tarjetas |
| `tests` | Pruebas que se pasan en el ordenador |

## Cómo compilarlo

Con [Docker](https://www.docker.com), ejecuta esto dentro de la carpeta `code`. Deja ahí `bigtrain.3dsx`:

```
./compilar.sh
```

Con [devkitPro](https://devkitpro.org) instalado (paquete `3ds-dev`), `make` hace lo mismo. Casi todos los archivos de `tests` dicen en la primera línea cómo se pasan; `bash tests/juegos.sh` pasa los de los minijuegos.

## Cómo ayudar

- **Sin programar:** usa el [buzón de sugerencias](../../../issues/new?template=sugerencia.yml).
- **Con código:** publica antes tu idea, para que dos personas no hagan lo mismo. Después manda el cambio en una pull request que haga una sola cosa.

La app tiene que ir fluida en la consola original de 2011, cada texto necesita su español y su inglés, y nadie puede perder nunca sus entrenos.

[Volver a la portada](../README.es.md)
