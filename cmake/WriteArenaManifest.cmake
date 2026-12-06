file(SHA256 "${executable}" digest)
file(WRITE "${manifest}.tmp" "${digest}\n")
file(RENAME "${manifest}.tmp" "${manifest}")
