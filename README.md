# ModernWood keyboard ![Generic badge](https://img.shields.io/badge/Version-1.1-brightgreen.svg) ![Generic badge](https://img.shields.io/github/last-commit/Electroner/ModernWood)


En este repositorio encontrarás desde los datasheet de cada parte que he usado hasta los archivos originales del AutoCAD, con todos los archivos descargados deberías ser capaz de poder crear y manufacturar este teclado sin ningún problema.

Este teclado usa un ESP32-S3 como controlador y un decodificador/Demultiplexor 74HC154D 4-a-16, Suficiente para conseguir un tiempo de polling igual o superior a los mejores teclados comerciales actuales (20kHz). Pruebas realizadas con el código actual. Además se ha decidido "prescindir" de un teclado numérico real, y lo que se ha hecho es conectar los números del numpad a los números de la parte superior del teclado, por lo que las teclas tanto del numpad como los de la parte superior son los mismos, al igual con el intro y "." (Ver Esquemática).

Para el cuerpo del teclado se ha optado por omitir de forma completa el Plate o panel superior, ya que dificulta el mantenimiento y el montaje. Se ha optado solo por poner una ventana de metacrilato en la parte de la electrónica para cubrirla de forma semicompleja y protegerla de golpes. La base del teclado es de madera. Esta será la que más guste al usuario, aunque se recomiendan jatoba, sucupira o mansonia.

Este además dispone de una pantalla donde se encontraran todas las configuraciones del teclado, además de la opción para habilitar o deshabilitar el funcionamiento por bluetooth.

## Imagenes

![TECLADO](https://github.com/Electroner/ModernWood/blob/main/Images/ModernLogo.png)

---------------------------------------------------------------------------------------------

![01](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/01.jpg)

![02](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/02.jpg)

![03](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/03.jpg)

![04](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/04.jpg)

![05](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/05.jpg)

![06](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/06.jpg)

![07](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/07.jpg)

![08](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/08.jpg)

![09](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/09.jpg)

![10](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/10.jpg)

![11](https://raw.githubusercontent.com/Electroner/ModernWood/main/Images/Product/11.jpg)

---------------------------------------------------------------------------------------------

Vista Previa de la PCB:

![PLANO](https://github.com/Electroner/ModernWood/blob/main/Images/PCB/Board.png)

Schematic:

![PLANO](https://github.com/Electroner/ModernWood/blob/main/Images/PCB/Schematic.png)

### Piezas (Electronica)

```plaintext
PARTS

MUX 		| CD74HC154M96 (SOIC-24-300mil) | x1
CAPACITOR 	| 293D105X9035A2TE3 1uF (1206) 	| x5
RESISTOR	| RT0805BRD071KL 1k (0805)	| x5
RESISTOR	| RC0805FR-071ML 1M (0805)	| x3
RESISTOR	| 0805W8F2004T5E 2M (0805)	| x2
RESISTOR	| RC0805FR-073M74L 4M (0805)	| x1 (Is better if its 3.7M)
BATT PROTECTOR	| TP4056 (C725790) 		| x1
BATT PROTECTOR	| DW01A (SOT23-6) 		| x1
BATT PROTECTOR	| ME6211C33M5G (SOT-23-5) 	| x1
BATT PROTECTOR	| FS8205A (TSSOP-8) 		| x1
MAIN CHIP	| ESP32-S3 (SMD,18x25.5mm)	| x1
LEDS		| WS2812B (C114586)		| x10
DIODE		| 1N5819W (SOD123FL)		| x96
```

## Recursos Usados

-   [Alguna Investigacion y aprendizaje](https://github.com/w4ilun/pocket-keyboard)

Y varias paginas para datos concretos como funciones en eagle,ayuda con el bootloader y ejemplos de otros teclados.

-   [Ayuda con el bootloader](https://forum.arduino.cc/t/burning-bootloader-to-custom-board-atmega32u4/890015)
-   [Ayuda con el N-key](https://forum.arduino.cc/t/how-to-program-n-key-rollover-atmega32u4/938418)

## Software Usado

-   [Editor de Layaout Teclado](http://www.keyboard-layout-editor.com/)
-   [Autocad](https://www.autodesk.es/products/autocad/overview?term=1-YEAR&tab=subscription)
-   [FreeCad](https://www.freecadweb.org/)
-   [Eagle](https://www.autodesk.com/products/eagle/free-download)
-   [Componentes Eagle](https://componentsearchengine.com/)
-   [Produccion de la PCB](https://jlcpcb.com/)
-   [Compra de los componentes](https://lcsc.com/)
-   [Corte de metacrilato (Tienda Local)](https://ecoplasticlaser.com/)

## Funciones

### Capa de Ctrl derecho: multimedia y macros

Manteniendo pulsado **Ctrl derecho** y pulsando otra tecla se ejecuta una acción (por USB o Bluetooth):

| Tecla | Acción | Tecla | Acción | Tecla | Acción |
|-------|--------|-------|--------|-------|--------|
| F1 | Play / Pausa | F5 | Silenciar | F9 | Correo |
| F2 | Stop | F6 | Volumen - | F10 | Navegador |
| F3 | Pista anterior | F7 | Volumen + | F11 | Mi PC |
| F4 | Pista siguiente | F8 | Calculadora | F12 | Buscar |
| Esc | Grabar macro | ImpPant | Macro 1 | Bloq Despl / Pausa | Macro 2 / 3 |

Ctrl derecho sigue funcionando como Ctrl normal con el resto de teclas (Ctrl+C, Ctrl+flechas...). Para los atajos con Ctrl + F (Ctrl+F4, Ctrl+F5...) usa el Ctrl izquierdo.

**Macros:** `Ctrl dcho + Esc` empieza a grabar (los bordes de los indicadores de Bloq Mayús/Num se ponen rojos), se escribe lo que se quiera y `Ctrl dcho + ImpPant / Bloq Despl / Pausa` lo guarda en la macro 1 / 2 / 3. Fuera de la grabación, esas mismas combinaciones reproducen la macro. `Ctrl dcho + Esc` otra vez cancela la grabación. Las macros se guardan en el teclado.

La tecla de capa (`LAYER_KEY`) y la tabla de acciones por defecto (`DEFAULT_LAYER`) están en `ModernWood/include/Layer.h`.

### Pantalla

- **Bloq Mayús / Bloq Num:** dos indicadores en la barra superior (flecha y N) que se iluminan con el estado que manda el PC.
- **Carga:** se dibuja un rayo sobre la batería mientras está cargando (pin CHRG del TP4056).
- **Idioma:** el menú puede mostrarse en inglés o en español (Config → Language / Idioma).

### LEDs

Modos: Color, Blanco, Arcoiris, **Reactivo** (se iluminan al teclear), **Respirar** y **Batería** (de rojo a verde según la carga). "Velocidad Leds" ajusta los modos animados.

### Conexión

- **USB con N-Key Rollover:** se pueden pulsar todas las teclas que se quiera a la vez. Por Bluetooth el límite sigue siendo de 6.
- **Bluetooth:** se activa y desactiva desde el menú sin reiniciar el teclado. **Por seguridad no se guarda: el teclado siempre arranca con el Bluetooth apagado** y hay que activarlo cada vez.
- **3 dispositivos Bluetooth:** "Dispositivo Ble" 1 / 2 / 3. Cada uno aparece como un aparato distinto ("ModernWood", "ModernWood 2", "ModernWood 3") con su propio emparejamiento.
- **Activar Teclado:** si se desactiva, el teclado deja de enviar teclas (FN y el menú siguen funcionando).

## Compilar y flashear

El proyecto es de [PlatformIO](https://platformio.org/) y está en la carpeta `ModernWood`:

```
pio run -d ModernWood             # compilar
pio run -d ModernWood -t upload   # compilar y flashear
```

La configuración de la pantalla (TFT_eSPI, ST7735 80x160) está en los `build_flags` de `platformio.ini`, así que ya **no** hace falta modificar `User_Setup_Select.h` de la librería cuando se actualiza.

**Modo actualización:** en el menú Info/Help → "Update Mode" el teclado se reinicia en modo descarga, listo para flashear por USB sin usar el botón BOOT. Para salir sin flashear, pulsa el botón RESET de la placa (el más cercano a la pantalla).

**Script de flasheo (`flash.py`):** lánzalo y luego pon el teclado en "Update Mode" (o pulsa RESET). Detecta el puerto solo, reintenta si se corta y comprueba que el teclado arranca. Solo escribe la aplicación (0x10000), así que se conservan la configuración, las teclas y las macros. Necesita `pip3 install --user esptool`.

```
python3 flash.py                 # firmware recién compilado (si no hay, el de ModernWood/bin)
python3 flash.py --bin           # firmware de ModernWood/bin
python3 flash.py ruta/firmware.bin
python3 flash.py --restore backup_modernwood.bin   # copia completa de la flash (lo borra todo, pide confirmación)
```

A mano, con esptool:

```
python3 -m esptool --chip esp32s3 write_flash 0x10000 ModernWood/bin/firmware.bin
```

**Linux:** ModemManager puede reiniciar el teclado al sondear su puerto serie durante el arranque. Para que lo ignore:

```
echo 'ATTRS{idVendor}=="303a", ENV{ID_MM_DEVICE_IGNORE}="1"' | sudo tee /etc/udev/rules.d/99-espressif-no-modemmanager.rules && sudo udevadm control --reload-rules
```
