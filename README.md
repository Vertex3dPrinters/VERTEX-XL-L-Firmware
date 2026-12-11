# VERTEX XL · E3D V6 · 3.14.1

[Español](#español) · [English](#english) · [Release](https://github.com/Vertex3dPrinters/VERTEX-XL-L-Firmware/releases/tag/vtx3.14.1-8237)

## Español

Código fuente de la versión estable **3.14.1** (compilación **8237**) para VERTEX XL con placa Einsy y hotend E3D V6. Usa exclusivamente el HEX de la publicación para esta combinación de hardware. El archivo incluye la aplicación y los catálogos externos. Esta imagen no incluye el cargador de arranque ni el firmware del controlador USB.

El selector LCD ofrece **English**, **Espanol**, **Cestina** y **Polski**. El aviso de detección de impresora se conserva en inglés en checo y polaco. La variante usa PID y las comprobaciones de temperatura mínima, máxima y de pérdida de control térmico. El modelo térmico opcional de Prusa está desactivado.

### Compilar y verificar en Windows

Extrae el código en una ruta corta. Usa Python 3.13 y Git. Desde la raíz, ejecuta los comandos de [Build](#build). El primer paso descarga las herramientas del proyecto. El segundo configura la variante V6 y genera el HEX con la numeración histórica de los mensajes. El tercero verifica el selector y los textos en el simulador AVR. Los archivos intermedios de CMake usan otra numeración. Usa el archivo final que coincide con la suma SHA-256 publicada.

## English

Source for stable release **3.14.1** (build **8237**) for the VERTEX XL with an Einsy board and E3D V6 hotend. Use the release HEX only on this hardware combination. It contains the application and external language catalogs. The bootloader and USB controller firmware are outside the scope of this image.

The LCD selector lists **English**, **Espanol**, **Cestina** and **Polski**. The printer detection message remains in English in Czech and Polish. The variant uses PID, minimum and maximum temperature checks and thermal runaway protection. The optional Prusa thermal model is disabled.

### Build

Extract the source to a short path on Windows. Use Python 3.13 and Git. From the source root, bootstrap the toolchain, build the V6 image and run the AVR menu simulation.

```powershell
python utils/bootstrap.py
python build_v6.py
python simulate_v6.py build-v6
```

The build pins the original upstream version metadata, then rebuilds the catalogs from the PO files using the installed message IDs. Intermediate CMake images have a different message layout. The packaging script checks the final SHA-256 before writing the release file.

- `build-v6/VERTEX_XL_E3D_V6_3.14.1-8237_EN_ES_CS_PL.hex`
- SHA-256 `9ee0d0199556bd152ec58d71f4ae0d1208cd056a4cfefbc559bdf6d922f4c181`
- [AVR menu results / Resultados de menús AVR](menus.json)

## Licencia y créditos / License and credits

[GPL-3.0](LICENSE) · VERTEX 3D · [Prusa Firmware 3.14.1](https://github.com/prusa3d/Prusa-Firmware/tree/74a577bc0e5902767b072ee85f499dc1361bf6ba) · [Marlin](https://github.com/MarlinFirmware/Marlin)
