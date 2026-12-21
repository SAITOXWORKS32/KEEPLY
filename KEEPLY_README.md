# KEEPLY (fork do Krita) — módulo de mangá

## Arquivos novos
| Caminho | Função |
|---|---|
| `libs/ui/keeply/KeeplyMangaConfig.{h,cpp}` | Todas as configurações (KConfigGroup "Keeply"), presets B4/A4 600 dpi |
| `libs/ui/keeply/KeeplyMouseAssist.{h,cpp}` | Motor do **Uso Manual**: reta automática, RDP + Bézier (Schneider), afinamento por velocidade, trava Shift 0/45/90 |
| `plugins/dockers/keeply/*` | Docker "KEEPLY Studio" (QSS escuro), plugin, `.action`, CMake |

## Arquivos do Krita modificados
- `libs/ui/CMakeLists.txt` — compila os 2 arquivos do motor dentro do `kritaui`
- `libs/ui/tool/kis_tool_freehand.{h,cc}` — ganchos: gravar traço, Shift ortogonal, substituir traço ao soltar o mouse
- `libs/ui/tool/kis_tool_freehand_helper.{h,cpp}` — `replaceStrokeWithPath()`
- `libs/ui/tool/kis_painting_information_builder.cpp` — pressão simulada ao vivo (afinamento inicial + velocidade)
- `plugins/dockers/CMakeLists.txt` — `add_subdirectory(keeply)`
- `krita/krita5.xmlgui` — barra "KEEPLY" (desfazer/refazer, espelhar, snap, Uso Manual)

## Estado
Funcional (código escrito): Uso Manual completo, configurações persistentes, docker com todas as abas, curva de pressão, estabilizador, guias de corte/sangria/área segura.
Somente configuração + UI (motor ainda não escrito): corte de quadros, retícula GLSL, extração de linha, linhas de foco, perspectiva, balões vetoriais, modo 1-bit, bloqueio de toque, mapeamento dos botões da caneta, ocultar ferramentas.
