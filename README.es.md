# openOfficeTab

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [Français](README.fr.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **Español** · [Português (Brasil)](README.pt-BR.md)

**Pestañas de documentos al estilo de un navegador para Word, Excel y PowerPoint.**

Software gratuito y de código abierto (MIT). Compatible con Office de escritorio de 32 y 64 bits en Windows de 64 bits. El centro de administración es de 64 bits.

[Descargar v0.3.3](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.3) · [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.3.3) · [Notas de la versión](docs/release-notes-v0.3.3.md)

En 0.3.3 puedes buscar por nombre de archivo en la lista de documentos. Las pestañas laterales son más altas, el área de activación en el borde es más amplia y los menús de pestañas tienen esquinas redondeadas.

En 0.3.2, la barra de pestañas puede colocarse a la izquierda o a la derecha, cambiar de ancho y contraerse. Opcionalmente, aparece de forma temporal al acercar el ratón al borde de la ventana. El centro de administración reúne las opciones de pestañas y permite exportar e importar la configuración en JSON. En Word, el color de la barra se adapta al área de trabajo en los modos compatibles.

## Instalación y actualizaciones

1. Guarda tus archivos y cierra Word, Excel, PowerPoint y el centro de administración de openOfficeTab.
2. Ejecuta `openOfficetab-0.3.3-setup-x64.exe` y elige los componentes de Office. Para usar el ZIP, extráelo por completo y ejecuta `Install.cmd`.
3. Vuelve a abrir un documento en Office. La barra de pestañas aparece debajo de la cinta de opciones. El instalador selecciona el complemento de 32 o 64 bits según tu Office.
4. Para desinstalar, usa el centro de administración o ejecuta `Uninstall.cmd` desde el ZIP. La configuración y los registros se conservan de forma predeterminada.

Comprueba el SHA-256 del instalador con el archivo `SHA256SUMS.txt` incluido en la publicación.

```powershell
Get-FileHash .\openOfficetab-0.3.3-setup-x64.exe -Algorithm SHA256
```

## Uso básico

- Haz clic para cambiar de documento, arrastra para reordenar y pulsa el botón central del ratón para cerrar una pestaña. Usa **＋** para crear documentos.
- Haz clic derecho en una pestaña y elige **Ordenar el grupo por nombre de archivo**. Solo se ordena el grupo actual. Los números al final del nombre se ordenan de forma natural, como 1, 2, 10.
- Cuando hay muchas pestañas, se muestran en varias filas. Arrastra el borde derecho de una pestaña para cambiar su anchura. Desde el centro de administración puedes ajustar el desplazamiento en una fila, los colores de la barra separada y los atajos.
- Usa la cinta o el menú de pestaña para mover un documento a una ventana independiente. Los grupos mixtos de Office son experimentales. Se añaden documentos de forma manual y el grupo se conserva durante la sesión.
- Las presentaciones PPTX normales y Strict pueden permanecer abiertas al cambiarles el nombre. Otros formatos compatibles pueden cerrarse y volver a abrirse, lo que puede borrar el historial de deshacer.

## Idioma de la interfaz

Selecciona **Español** o la configuración de Windows en el centro de administración. El complemento, el instalador y la ventana de actualización comparten la preferencia. Los nombres de archivos reales, las rutas y el contenido de los documentos se muestran en su idioma original.

En idiomas distintos del chino simplificado, inglés y francés puede haber texto cortado, saltos de línea incómodos o errores de traducción. Indica el idioma y la página o menú afectados. Si puedes, adjunta una captura.

[Informar de un problema](https://github.com/xlennart/openOfficeTab/issues/new?template=bug_report.yml) · [Guía de instalación (English)](docs/installation.en.md) · [MIT](LICENSE)
