# Luzes do teclado

Programa para Windows que controla as luzes do teclado Machenike K500-B61 ao vivo: copia a tela, acompanha a música, reage às teclas e mais. Também troca a função das teclas: combinações (segurar uma tecla muda as outras), textos, macros, volume de um programa só, microfone e teclas próprias por programa. Enquanto uma combinação está ativa, uma cola na tela mostra o que cada tecla faz.

## Compilar

Precisa do Visual Studio Build Tools 2022 com C++. No PowerShell:

```powershell
& ".\codigo\compilar.bat"
```

O resultado é `Luzes do teclado.exe`, nesta pasta.

## Pastas do código

- `nucleo`: cores, modos de luz e ajustes
- `entrada`: tela, som, capa do álbum, teclas e uso do PC
- `saida`: envio das cores ao teclado, volume dos programas, microfone e início com o Windows
- `tela`: janela, controles e a cola na tela (`cola.cpp`). O menu tem três grupos: Luzes (Efeitos, Reações e avisos, Luz de cada tecla), Teclas (Mudar teclas, Modelos prontos, Macros) e Geral (Por programa, Ajustes)
- `mapeador`: troca de teclas, combinações (no código, "camadas") e macros
- `conferir.cpp`: conferências sem abrir a janela (`--conferir`, `--teclas`, `--som`, `--cola`, `--foto`, `--testar`, `--ouvir`). Em `--foto`, as páginas são numeradas na ordem do menu, de 0 a 7; `menor` antes dos cliques usa o tamanho mínimo da janela

## Segurança

O programa só envia o pacote temporário de cores do modo música, e só depois de conferir que o canal é exatamente o esperado. Nada é gravado no teclado e o firmware nunca é tocado. Outros teclados com o mesmo código USB (258A:0049) já foram inutilizados por comandos errados: não acrescente outros envios.

As trocas de tecla acontecem no Windows, nunca no teclado. Só valem com o programa aberto, e Esc cinco vezes seguidas desliga todas.
