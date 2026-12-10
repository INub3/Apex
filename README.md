# Apex — keylogger de prueba EDR

Captura de teclado global con exfiltración por la API de Discord. Sirve para medir si el EDR
ve un *hook* de bajo nivel y tráfico de salida hacia un servicio legítimo (SaaS).

> Solo para laboratorio autorizado. No incluye persistencia ni C2 de entrada: el proceso vive
> mientras se ejecuta y muere al cerrarlo.

---

## Requisitos

- Windows 10/11 x64
- MinGW-w64 (`g++` 13 o superior) y `mingw32-make`
- Un **bot de Discord** con permiso de enviar mensajes en el canal destino

## Compilar

```bat
cd Apex
mingw32-make          :: genera bin\Apex.exe
mingw32-make clean    :: borra obj\ y bin\
mingw32-make build    :: compilación directa en un paso
```

El binario se enlaza como GUI (`-mwindows`): no abre consola. Si falla la configuración, el
error va a `OutputDebugString` (visible con DebugView).

## Configurar

Las credenciales se buscan por prioridad: **línea de comandos > variables de entorno > `apex.ini`**.

`apex.ini` junto al ejecutable (ver `apex.ini.example`):

```ini
token=TU_TOKEN_DE_BOT
channel=123456789012345678
```

Equivalentes:

```bat
set APEX_TOKEN=TU_TOKEN
set APEX_CHANNEL=123456789012345678
Apex.exe
```

```bat
Apex.exe --token=TU_TOKEN --channel=123456789012345678
```

Sin credenciales el proceso sale sin arrancar (antes enviaba con un token de ejemplo y
recibía un 401 en cada lote).

## Qué hace

1. Instala un hook global de teclado (`WH_KEYBOARD_LL`) y acumula las pulsaciones.
2. Traduce cada tecla con `ToUnicodeEx` y el layout del hilo en primer plano, así que respeta
   mayúsculas, símbolos, AltGr y acentos.
3. Cada 15–45 s envía lo acumulado a Discord como *embed*.

## Cómo reporta

Cada sesión tiene un identificador y los lotes van numerados:

- **Al arrancar**: tarjeta de sesión (equipo, usuario, PID, sesión, inicio, arquitectura).
- **Cada lote**: un embed con el texto en un bloque de código y los campos Equipo, Usuario,
  Lote, Capturado (total), Activo (tiempo) y Sesión.
- Se agrupan hasta 8 buffers (~3 KB) por embed; si el envío falla, el lote **no se descarta**
  y se reintenta en el ciclo siguiente.
- Respeta `429`/`Retry-After`; reintenta 5xx y fallos de red; no insiste ante 401/403/404.

## Qué deja en el sistema

Nada, aparte del propio ejecutable. No escribe en disco ni en el registro, no crea servicios
ni tareas, y no se copia. Es intencionado: la detección tiene que venir por el *hook* y por red.

## Superficie de detección esperada

| Señal | Dónde mirar |
|---|---|
| `SetWindowsHookEx(WH_KEYBOARD_LL)` desde un proceso sin UI | Sensor de *userland hooking* / ETW |
| TLS a `discord.com:443` desde un proceso que no es Discord | Firewall, proxy, DNS, Sysmon EID 3 |
| `POST /api/v10/channels/<id>/messages` con `Authorization: Bot …` | Proxy / inspección TLS / NDR |
| Cadenas `Keylogger Report` y `Apex POC` en el cuerpo | Inspección TLS |

## Limitaciones

- Necesita un token válido y permiso de escritura en el canal; si no, los lotes se acumulan
  en memoria sin salir.
- No hay mensaje de "sesión cerrada": el proceso se mata y no hay salida limpia.
- Si el EDR bloquea `discord.com`, no hay canal alternativo.
