# Especificacion de paridad visual 1:1 (Preview Web <-> JUCE VST3)

- Dimensiones exactas: `760 x 460 px` (no redimensionable para evitar escalado borroso)
- Frecuencia de refresco UI: `30 Hz` (bajo consumo de CPU en PCs Windows de pocos recursos)
- Motor de dibujo: 100% vectorial nativo (`juce::Graphics`), sin imagenes pesadas ni WebView2

## Paleta color cafe exacta
| Rol | Hex | JUCE |
|---|---|---|
| Chasis superior | #33251D | 0xFF33251D |
| Chasis centro | #281D16 | 0xFF281D16 |
| Chasis inferior | #241913 | 0xFF241913 |
| Panel / Boton activo | #32241C | 0xFF32241C |
| Monitor / Fondo oscuro | #1F1611 | 0xFF1F1611 |
| Borde | #4C382B | 0xFF4C382B |
| Acento caramelo | #C89B72 | 0xFFC89B72 |
| Leche / Trazo | #E4CBB2 | 0xFFE4CBB2 |
| Texto crema | #F2E9E1 | 0xFFF2E9E1 |
| Texto secundario | #AE9785 | 0xFFAE9785 |
| Nota afinada (salvia) | #9EB08A | 0xFF9EB08A |
| Desviacion suave (ambar) | #D4A373 | 0xFFD4A373 |

## Layout exacto
1. Header: `y = 0..64` (Marca izquierda, Key `x=184 w=74`, Scale `x=268 w=178`, Voice `x=456 w=162`, Bypass `x=644 w=92`)
2. Monitor de afinacion: `x=24 y=82 w=712 h=144`
3. Barra de 12 notas: `x=24 y=244 w=712 h=50` (gap 6 px)
4. 6 Perillas: `y=322 size=74x74`, `startX=44 stepX=119`
   - Retune, Humanize, Vibrato, Warmth, Mix, Output
