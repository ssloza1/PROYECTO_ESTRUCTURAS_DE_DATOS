#!/usr/bin/env python3
"""Pruebas AISLADAS de señales: cada caso lanza el programa como proceso HIJO
en un PTY propio, con tiempo maximo y recuperacion (SIGCONT/SIGKILL). Nunca
se envia una señal al proceso de pruebas. Datos: copia del ejemplo ficticio."""
import os, pty, sys, time, signal, select, shutil, tempfile, hashlib

BIN, EJEMPLO = sys.argv[1], sys.argv[2]
TIEMPO_MAX = 8.0

def leer(fd, segundos):
    datos, fin = b"", time.time() + segundos
    while time.time() < fin:
        r, _, _ = select.select([fd], [], [], 0.1)
        if r:
            try: b = os.read(fd, 4096)
            except OSError: break
            if not b: break
            datos += b
    return datos.decode("utf-8", "replace")

def lanzar(ruta):
    pid, fd = pty.fork()
    if pid == 0:
        os.execv(BIN, [BIN, ruta])
    return pid, fd

def esperar(pid, segundos):
    fin = time.time() + segundos
    while time.time() < fin:
        p, st = os.waitpid(pid, os.WNOHANG | os.WUNTRACED)
        if p: return st
        time.sleep(0.05)
    return None

def limpiar(pid):
    try:
        os.kill(pid, signal.SIGCONT); os.kill(pid, signal.SIGKILL); os.waitpid(pid, 0)
    except (ProcessLookupError, ChildProcessError): pass

def hash_archivo(r): return hashlib.sha256(open(r, "rb").read()).hexdigest()

def describir(st):
    if st is None: return "sin terminar (tiempo agotado)"
    if os.WIFEXITED(st): return f"termino con codigo {os.WEXITSTATUS(st)}"
    if os.WIFSIGNALED(st): return f"terminado por señal {os.WTERMSIG(st)}"
    if os.WIFSTOPPED(st): return f"detenido por señal {os.WSTOPSIG(st)}"
    return str(st)

resultados = []
def caso(nombre, fn):
    d = tempfile.mkdtemp(prefix="senal_")
    ruta = os.path.join(d, "datos_ficticios.txt"); shutil.copy(EJEMPLO, ruta)
    antes = hash_archivo(ruta)
    pid, fd = lanzar(ruta)
    try:
        ok, detalle = fn(pid, fd, ruta, antes)
    except Exception as e:
        ok, detalle = False, f"excepcion: {e}"
    finally:
        limpiar(pid); os.close(fd)
    # El archivo debe seguir siendo legible por el programa (sin corrupcion).
    integro = open(ruta, encoding="utf-8").read().count("[ASISTENCIAS]") == 1 and not os.path.exists(ruta + ".tmp")
    resultados.append((nombre, ok and integro, detalle + ("" if integro else " | ARCHIVO DAÑADO")))
    shutil.rmtree(d, ignore_errors=True)

def ctrl_c_en_menu(pid, fd, ruta, antes):
    leer(fd, 1.5); os.write(fd, b"\x03")
    st = esperar(pid, TIEMPO_MAX)
    return st is not None, describir(st) + ("; datos sin cambios" if hash_archivo(ruta) == antes else "; datos modificados")

def ctrl_c_durante_registro(pid, fd, ruta, antes):
    leer(fd, 1.5); os.write(fd, b"1\n"); leer(fd, 0.5); os.write(fd, b"1\n"); leer(fd, 0.5)
    os.write(fd, b"1700000035\n"); leer(fd, 0.5); os.write(fd, b"\x03")
    st = esperar(pid, TIEMPO_MAX)
    sin_parcial = "1700000035" not in open(ruta, encoding="utf-8").read()
    return st is not None and sin_parcial, describir(st) + ("; no quedo registro a medias" if sin_parcial else "; QUEDO REGISTRO PARCIAL")

def ctrl_z_y_reanudar(pid, fd, ruta, antes):
    leer(fd, 1.5); os.write(fd, b"\x1a")
    st = esperar(pid, 3)
    detenido = st is not None and os.WIFSTOPPED(st)
    os.kill(pid, signal.SIGCONT); time.sleep(0.3)
    os.write(fd, b"0\n"); salida = leer(fd, 2)
    st2 = esperar(pid, TIEMPO_MAX)
    termino = st2 is not None and os.WIFEXITED(st2) and os.WEXITSTATUS(st2) == 0
    # Sin un shell con control de trabajos el grupo de procesos queda huerfano y el
    # nucleo descarta SIGTSTP de la terminal: se acepta "detenido" o "ignorado",
    # lo que importa es que despues el programa siga respondiendo y salga bien.
    estado = "detenido" if detenido else "ignorado por el nucleo (grupo huerfano, sin shell)"
    return termino, f"Ctrl+Z: {estado}; tras SIGCONT y opcion 0: {describir(st2)}"

def sigterm(pid, fd, ruta, antes):
    leer(fd, 1.5); os.kill(pid, signal.SIGTERM)
    st = esperar(pid, TIEMPO_MAX)
    return st is not None, describir(st) + ("; datos sin cambios" if hash_archivo(ruta) == antes else "; datos modificados")

def cierre_terminal(pid, fd, ruta, antes):
    leer(fd, 1.5); os.kill(pid, signal.SIGHUP)
    st = esperar(pid, TIEMPO_MAX)
    return st is not None, describir(st)

caso("Ctrl+C en el menu principal", ctrl_c_en_menu)
caso("Ctrl+C a mitad del registro de un docente", ctrl_c_durante_registro)
caso("Ctrl+Z, SIGCONT y salida normal", ctrl_z_y_reanudar)
caso("SIGTERM en el menu", sigterm)
caso("SIGHUP (cierre de la terminal)", cierre_terminal)

fallos = 0
for n, ok, d in resultados:
    print(f"[{'OK' if ok else 'FALLO'}] {n}: {d}"); fallos += (not ok)
print(f"==== SEÑALES: {len(resultados)-fallos} aprobadas, {fallos} fallidas ====")
sys.exit(1 if fallos else 0)
