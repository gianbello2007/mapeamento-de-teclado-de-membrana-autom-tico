#!/usr/bin/env bash
# Gera firmware/CalcESP32S3/ca_bundle.h com as raizes de certificado usadas pelas
# APIs de IA (Anthropic, Google, OpenAI, Groq, OpenRouter... via Cloudflare/GTS/LE etc).
# Uso: tools/gen_ca_bundle.sh [/etc/ssl/certs]
set -euo pipefail
DIR="${1:-/etc/ssl/certs}"
OUT="firmware/CalcESP32S3/ca_bundle.h"
CERTS=(
  ISRG_Root_X1 ISRG_Root_X2
  GTS_Root_R1 GTS_Root_R3 GTS_Root_R4
  GlobalSign_Root_CA_-_R3 GlobalSign_Root_CA_-_R6
  DigiCert_Global_Root_G2 DigiCert_Global_Root_G3
  Amazon_Root_CA_1 Amazon_Root_CA_3
  USERTrust_RSA_Certification_Authority USERTrust_ECC_Certification_Authority
  SSL.com_Root_Certification_Authority_RSA SSL.com_Root_Certification_Authority_ECC
  Sectigo_Public_Server_Authentication_Root_R46 Sectigo_Public_Server_Authentication_Root_E46
  Microsoft_RSA_Root_Certificate_Authority_2017 Microsoft_ECC_Root_Certificate_Authority_2017
  Starfield_Root_Certificate_Authority_-_G2 Go_Daddy_Root_Certificate_Authority_-_G2
)
{
  echo "// Gerado por tools/gen_ca_bundle.sh - certificados raiz publicos (PEM concatenados)"
  echo "#pragma once"
  echo "static const char CA_BUNDLE[] ="
  for c in "${CERTS[@]}"; do
    echo "// $c"
    sed -n '/-----BEGIN CERTIFICATE-----/,/-----END CERTIFICATE-----/p' "$DIR/$c.pem" | sed 's/^/"/; s/$/\\n"/'
  done
  echo ";"
} > "$OUT"
echo "ok: $OUT ($(grep -c BEGIN "$OUT") certificados, $(wc -c < "$OUT") bytes)"
