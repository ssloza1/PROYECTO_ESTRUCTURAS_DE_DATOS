"""Registro interactivo de prueba en Linux. Ejecutar desde la raíz del proyecto."""
from pathlib import Path
import tempfile
import pexpect

with tempfile.TemporaryDirectory() as tmp:
    ruta = Path(tmp) / 'datos.txt'
    proc = pexpect.spawn('bin/asistencia', [str(ruta)], encoding='utf-8', timeout=4)
    try:
        def paso(pregunta, teclas, eco=None):
            proc.expect_exact(pregunta)
            proc.send(teclas + '\r')
            proc.expect_exact('\r\n')
            if eco is not None:
                visible = ''
                for ch in proc.before:
                    visible = visible[:-1] if ch == '\b' else visible + ch
                assert visible == eco, repr(proc.before)
            print('Correcto —', pregunta.strip(), eco if eco is not None else '')

        menu = 'Seleccione una opción: '
        paso(menu, 's\x7fc\x7fx1', '1')
        paso(menu, 'c1s', '1')
        paso('Cédula: ', 'c\x7fs1700a000027', '1700000027')
        paso('Nombres: ', 'Steven Alexander')
        paso('Apellidos: ', 'Allauca Valladolid')
        paso('Dirección: ', 'Puembo')
        paso('Teléfono: ', '099s13456a67', '0991345667')
        paso('Carné: L0040', 'c\x7f12s46', '1246')
        paso('¿Confirmar registro? (s/n, 0 para volver): ', 's')
        paso(menu, '1', '1')
        paso('Cédula: ', 'CaNcElAr', 'CaNcElAr')
        paso(menu, '4', '4')
        paso('Cantidad de NRC (1-50, 0 para volver): ', '1')
        paso('Nombre de la materia 1: ', 'Redes')
        paso('¿Desea generar los NRC? (s/n, 0 para volver): ', 's')
        paso(menu, '5', '5')
        paso('Cédula del docente: ', '1700000027')
        paso('Elija un NRC disponible: ', '32500')
        paso('Elija los días separados por comas (ej. 1,3,5): ', 'D1,3a,4\x7f5', '1,3,5')
        paso('9 para salir): ', '0')
        paso(menu, 'SaLiR', 'SaLiR')
        proc.expect(pexpect.EOF)
        proc.close()
        assert proc.exitstatus == 0
        datos = ruta.read_text(encoding='utf-8')
        assert datos.count('1700000027|') == 1
        assert '|0991345667|L00401246|' in datos
        print('Correcto — un registro confirmado y ningún registro parcial.')
    finally:
        proc.close(force=True)
