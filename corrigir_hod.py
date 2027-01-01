#!/usr/bin/env python3
# Rode na raiz do repositorio: python3 corrigir_hod.py
import re, sys

def ler(p): return open(p, encoding="utf-8", newline="").read().replace("\r\n", "\n")

p, w, r = "tools/patch_core.sh", ".github/workflows/build.yml", "src/gba_runner.c"
sh, yml, c = ler(p), ler(w), ler(r)

# 1. Remove o espelhamento que aponta para fora do buffer da ROM
sh, n1 = re.subn(r"\n  awk '\n  /MAP_REGION\\\(read, 0x8000000,.*?mv \"\$C/memory\.c\.tmp\" \"\$C/memory\.c\"", "", sh, flags=re.S)
sh = sh.replace("# 7. Espelha cartucho (8MB -> 32MB) para evitar pagina NULL em 0x088006b6 (corrige crash HoD) e ajusta buffer para 8MB",
                "# 7. Ajusta o buffer da ROM para 8MB (mapeamento original do core)")

# 2. Guarda o ELF para localizar o crash com psp-addr2line
alvo = "          cp EBOOT.PBP release/PSP/GAME/CastlevaniaAdv/\n"
yml, n2 = yml.replace(alvo, alvo + "          mkdir -p release/debug && cp CastlevaniaAdv.elf release/debug/\n"), yml.count(alvo)

# 3. Remove opcao que o core nao le (o dynarec do HoD nunca foi desligado)
c, n3 = re.subn(r"\n[^\n]*\"tempgba_dynarec\"[^\n]*", "", c)

if (n1, n2, n3) != (1, 1, 1):
    sys.exit("Nada alterado: arquivos diferentes do esperado %s" % ((n1, n2, n3),))
for path, txt in ((p, sh), (w, yml), (r, c)):
    open(path, "w", encoding="utf-8", newline="").write(txt)
print("OK: 3 arquivos corrigidos")
