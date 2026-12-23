"""ML-DSA-44 (FIPS 204) solo con la biblioteca estándar de Python.

El servidor de actualizaciones firma sus respuestas con esta clave (CUP). El
programa `openssl` solo sabe hacerlo desde la 3.5 y Ubuntu 24.04 trae la 3.0:
así no hay que instalar nada en el servidor. Los nombres son los del estándar.

No es de tiempo constante. Aquí vale: quien pregunta no elige lo que se firma
más que por su huella, y cada firma lleva azar.

Comprobado con los vectores del NIST: prueba_servidor.py.
"""

from __future__ import annotations

import base64
import hashlib
import os

Q = 8380417
D = 13
TAU = 39
GAMMA1 = 1 << 17
GAMMA2 = (Q - 1) // 88
K = L = 4
ETA = 2
BETA = TAU * ETA
OMEGA = 80
LARGO_FIRMA = 32 + L * 576 + OMEGA + K
_INV256 = pow(256, -1, Q)
_OID = bytes.fromhex("0609608648016503040311")


def _inverso_bits(n: int) -> int:
    return int(f"{n:08b}"[::-1], 2)


_ZETAS = [pow(1753, _inverso_bits(i), Q) for i in range(256)]


def _h(datos: bytes, largo: int) -> bytes:
    return hashlib.shake_256(datos).digest(largo)


# Polinomios: listas de 256 enteros.

def _ntt(w: list[int]) -> list[int]:
    w = list(w)
    m, largo = 0, 128
    while largo:
        for inicio in range(0, 256, 2 * largo):
            m += 1
            z = _ZETAS[m]
            for j in range(inicio, inicio + largo):
                t = z * w[j + largo] % Q
                w[j + largo] = w[j] - t
                w[j] += t
        largo >>= 1
    return [x % Q for x in w]


def _ntt_inversa(w: list[int]) -> list[int]:
    w = list(w)
    m, largo = 256, 1
    while largo < 256:
        for inicio in range(0, 256, 2 * largo):
            m -= 1
            z = -_ZETAS[m]
            for j in range(inicio, inicio + largo):
                t = w[j]
                w[j] = t + w[j + largo]
                w[j + largo] = z * (t - w[j + largo]) % Q
        largo <<= 1
    return [x * _INV256 % Q for x in w]


def _por(a, b):
    return [x * y % Q for x, y in zip(a, b)]


def _suma(a, b):
    return [(x + y) % Q for x, y in zip(a, b)]


def _resta(a, b):
    return [(x - y) % Q for x, y in zip(a, b)]


def _centrado(x: int, m: int = Q) -> int:
    x %= m
    return x - m if x > m // 2 else x


def _norma(vector) -> int:
    return max(abs(_centrado(x)) for p in vector for x in p)


def _matriz_por(a, v_ntt):
    """A·v, fuera de la NTT."""
    salida = []
    for fila in a:
        total = [0] * 256
        for p, q in zip(fila, v_ntt):
            total = [t + x * y for t, x, y in zip(total, p, q)]
        salida.append(_ntt_inversa([t % Q for t in total]))
    return salida


# Bits: 256 valores de `bits` bits, el menos significativo primero.

def _empaquetar(p, bits: int) -> bytes:
    n = 0
    for i, x in enumerate(p):
        n |= x << (i * bits)
    return n.to_bytes(32 * bits, "little")


def _desempaquetar(datos: bytes, bits: int) -> list[int]:
    n = int.from_bytes(datos, "little")
    mascara = (1 << bits) - 1
    return [(n >> (i * bits)) & mascara for i in range(256)]


def _trozos(datos: bytes, largo: int):
    return [datos[i:i + largo] for i in range(0, len(datos), largo)]


# Muestreo.

def _uniforme(semilla: bytes) -> list[int]:
    largo = 1008
    while True:
        flujo = hashlib.shake_128(semilla).digest(largo)
        p = []
        for i in range(0, largo - 2, 3):
            z = flujo[i] | flujo[i + 1] << 8 | (flujo[i + 2] & 0x7F) << 16
            if z < Q:
                p.append(z)
                if len(p) == 256:
                    return p
        largo *= 2


def _corto(semilla: bytes) -> list[int]:
    largo = 272
    while True:
        p = []
        for byte in _h(semilla, largo):
            for medio in (byte & 15, byte >> 4):
                if medio < 15 and len(p) < 256:
                    p.append(2 - medio % 5)
        if len(p) == 256:
            return p
        largo *= 2


def _en_bola(semilla: bytes) -> list[int]:
    largo = 272
    while True:
        flujo = _h(semilla, largo)
        signos = int.from_bytes(flujo[:8], "little")
        c, k = [0] * 256, 8
        try:
            for i in range(256 - TAU, 256):
                while flujo[k] > i:
                    k += 1
                j = flujo[k]
                k += 1
                c[i] = c[j]
                c[j] = -1 if signos & 1 else 1
                signos >>= 1
            return c
        except IndexError:
            largo *= 2


def _expandir_a(rho: bytes):
    return [[_uniforme(rho + bytes([s, r])) for s in range(L)]
            for r in range(K)]


# Redondeos.

def _descomponer(r: int) -> tuple[int, int]:
    r %= Q
    r0 = _centrado(r, 2 * GAMMA2)
    if r - r0 == Q - 1:
        return 0, r0 - 1
    return (r - r0) // (2 * GAMMA2), r0


def _altos(v):
    return [[_descomponer(x)[0] for x in p] for p in v]


def _usar_pista(h: int, r: int) -> int:
    r1, r0 = _descomponer(r)
    if not h:
        return r1
    return (r1 + 1) % 44 if r0 > 0 else (r1 - 1) % 44


def _codificar_w1(w1) -> bytes:
    return b"".join(_empaquetar(p, 6) for p in w1)


class Clave:
    """Clave privada, a punto para firmar."""

    def __init__(self, rho, k, tr, s1, s2, t0):
        self.rho, self.k, self.tr = rho, k, tr
        self.a = _expandir_a(rho)
        self.s1 = [_ntt(p) for p in s1]
        self.s2 = [_ntt(p) for p in s2]
        self.t0 = [_ntt(p) for p in t0]
        t = [_suma(p, q) for p, q in
             zip(_matriz_por(self.a, self.s1), s2)]
        self.publica = rho + b"".join(
            _empaquetar([(x - _centrado(x, 1 << D)) >> D for x in p], 10)
            for p in t)
        if _h(self.publica, 64) != tr:
            raise ValueError("la clave ML-DSA-44 está dañada")

    @classmethod
    def de_semilla(cls, xi: bytes) -> "Clave":
        todo = _h(xi + bytes([K, L]), 128)
        rho, rho2, k = todo[:32], todo[32:96], todo[96:]
        s = [_corto(rho2 + i.to_bytes(2, "little")) for i in range(L + K)]
        s1, s2 = s[:L], s[L:]
        t = [_suma(p, q) for p, q in
             zip(_matriz_por(_expandir_a(rho), [_ntt(p) for p in s1]), s2)]
        t0 = [[_centrado(x, 1 << D) for x in p] for p in t]
        publica = rho + b"".join(
            _empaquetar([(x - y) >> D for x, y in zip(p, q)], 10)
            for p, q in zip(t, t0))
        return cls(rho, k, _h(publica, 64), s1, s2, t0)

    @classmethod
    def de_expandida(cls, sk: bytes) -> "Clave":
        if len(sk) != 2560:
            raise ValueError("clave ML-DSA-44 de tamaño incorrecto")
        cortos = [[ETA - x for x in _desempaquetar(t, 3)]
                  for t in _trozos(sk[128:128 + 96 * (L + K)], 96)]
        t0 = [[(1 << (D - 1)) - x for x in _desempaquetar(t, D)]
              for t in _trozos(sk[128 + 96 * (L + K):], 32 * D)]
        return cls(sk[:32], sk[32:64], sk[64:128], cortos[:L], cortos[L:], t0)

    @classmethod
    def de_pem(cls, texto: str) -> "Clave":
        """PKCS#8 de OpenSSL: la semilla, la clave expandida o las dos."""
        cuerpo = "".join(linea for linea in texto.splitlines()
                         if linea and not linea.startswith("-----"))
        der = base64.b64decode(cuerpo)
        _, fuera, _ = _der(der)
        _, _, resto = _der(fuera)  # versión
        _, algoritmo, resto = _der(resto)
        if algoritmo != _OID:
            raise ValueError("no es una clave ML-DSA-44")
        _, clave, _ = _der(resto)
        tipo, valor, _ = _der(clave)
        if tipo == 0x80:
            return cls.de_semilla(valor)
        if tipo == 0x04:
            return cls.de_expandida(valor)
        _, semilla, resto = _der(valor)
        _, expandida, _ = _der(resto)
        salida = cls.de_expandida(expandida)
        if cls.de_semilla(semilla).publica != salida.publica:
            raise ValueError("la semilla y la clave no coinciden")
        return salida

    def firmar(self, mensaje: bytes, azar: bytes | None = None) -> bytes:
        return self.firmar_interno(b"\0\0" + mensaje, azar)

    def firmar_interno(self, m: bytes, azar: bytes | None = None) -> bytes:
        azar = os.urandom(32) if azar is None else azar
        mu = _h(self.tr + m, 64)
        rho2 = _h(self.k + azar + mu, 64)
        kappa = 0
        while True:
            y = [[GAMMA1 - x for x in _desempaquetar(
                _h(rho2 + (kappa + i).to_bytes(2, "little"), 576), 18)]
                for i in range(L)]
            kappa += L
            w = _matriz_por(self.a, [_ntt(p) for p in y])
            c_til = _h(mu + _codificar_w1(_altos(w)), 32)
            c = _ntt(_en_bola(c_til))
            z = [_suma(p, _ntt_inversa(_por(c, s)))
                 for p, s in zip(y, self.s1)]
            if _norma(z) >= GAMMA1 - BETA:
                continue
            r = [_resta(p, _ntt_inversa(_por(c, s)))
                 for p, s in zip(w, self.s2)]
            if max(abs(_descomponer(x)[1])
                   for p in r for x in p) >= GAMMA2 - BETA:
                continue
            ct0 = [_ntt_inversa(_por(c, t)) for t in self.t0]
            if _norma(ct0) >= GAMMA2:
                continue
            # Dónde cambian los bits altos de w - c·s2 al sumarle c·t0.
            pistas = [[i for i, (x, y0) in enumerate(zip(p, q))
                       if _descomponer(x)[0] != _descomponer(x + y0)[0]]
                      for p, q in zip(r, ct0)]
            if sum(map(len, pistas)) > OMEGA:
                continue
            sitios = bytes(i for p in pistas for i in p)
            finales, total = [], 0
            for p in pistas:
                total += len(p)
                finales.append(total)
            return (c_til
                    + b"".join(_empaquetar(
                        [GAMMA1 - _centrado(x) for x in p], 18) for p in z)
                    + sitios.ljust(OMEGA, b"\0") + bytes(finales))


def verificar(publica: bytes, mensaje: bytes, firma: bytes) -> bool:
    """Para las pruebas y para comprobar la instalación."""
    if len(publica) != 1312 or len(firma) != LARGO_FIRMA:
        return False
    rho = publica[:32]
    t1 = [_desempaquetar(t, 10) for t in _trozos(publica[32:], 320)]
    c_til = firma[:32]
    z = [[GAMMA1 - x for x in _desempaquetar(t, 18)]
         for t in _trozos(firma[32:32 + 576 * L], 576)]
    if _norma(z) >= GAMMA1 - BETA:
        return False
    sitios, finales = firma[-OMEGA - K:-K], firma[-K:]
    pistas, desde = [], 0
    for hasta in finales:
        fila = sitios[desde:hasta]
        if hasta < desde or hasta > OMEGA or list(fila) != sorted(set(fila)):
            return False
        pistas.append(set(fila))
        desde = hasta
    if any(sitios[desde:]):
        return False
    mu = _h(_h(publica, 64) + b"\0\0" + mensaje, 64)
    c = _ntt(_en_bola(c_til))
    az = _matriz_por(_expandir_a(rho), [_ntt(p) for p in z])
    w1 = []
    for p, t, pista in zip(az, t1, pistas):
        ct = _ntt_inversa(_por(c, _ntt([x << D for x in t])))
        w1.append([_usar_pista(i in pista, x)
                   for i, x in enumerate(_resta(p, ct))])
    return _h(mu + _codificar_w1(w1), 32) == c_til


def _der(datos: bytes) -> tuple[int, bytes, bytes]:
    """(tipo, contenido, resto) del primer elemento DER."""
    tipo, largo, i = datos[0], datos[1], 2
    if largo & 0x80:
        n = largo & 0x7F
        largo = int.from_bytes(datos[2:2 + n], "big")
        i += n
    if len(datos) < i + largo:
        raise ValueError("clave cortada")
    return tipo, datos[i:i + largo], datos[i + largo:]
