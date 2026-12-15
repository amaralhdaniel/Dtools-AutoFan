# Dossie da Contraprova - 20261214_205048

- **Selo:** `APROVADO`
- **Duracao:** `34.23s`
- **SPRX SHA-256:** `6416A50069A1A1A0C584499E78E064005B86B6F631502A18264CB415589184F0`

## Achados por Gravidade: 0

## Etapa 1 - Classe P (Oraculo): 0 lacuna(s)

## Etapa 2 - Contratos C (UBSan) & Motores P8: 0 erro(s)
- CONTRATOS_REAIS_C_UBSAN_OK (ABI+UIUnica+ResgatePID+Teto72C+NoDeadlock+83C+Sensor+Topo2ln)
- test_p8_motores.py --no-asan: PASS

## Etapa 3 - Alta Hardness: 0 erro(s)
- Etapa 3 reexecutada com -Wstack-usage=1024 no harness x64 (shadow space Windows; build/wm intocado).
- test_p8_alto_esforco.py --estagio 3 --no-asan: PASS
