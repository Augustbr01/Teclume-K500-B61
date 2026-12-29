# Teclume K500-B61

**Português** | [English](README.en.md)

Luzes e teclas para o teclado **Machenike K500-B61**. Um programa grátis para Windows que controla as luzes ao vivo, troca a função das teclas e guarda tudo em perfis. Funciona em português, inglês e espanhol.

![Página de efeitos, com o teclado desenhado e as luzes ao vivo](docs/efeitos.png)

> [!WARNING]
> **As luzes são só para o K500-B61.** Teclados diferentes usam o mesmo código USB (258A:0049), e alguns já pararam de funcionar com comandos errados de outros programas. Na primeira vez, o programa pergunta o modelo. Se não tiver certeza, responda "Não, ou não sei".
>
> Até agora ele foi testado em **um único teclado**, com a versão interna 1.01, no Windows 11. Use por sua conta e risco: não há garantia.
>
> É um projeto independente, sem ligação com a Machenike.

## O que ele faz

**Luzes**
- 16 efeitos: copiar a tela, acompanhar a música, cores do álbum, uso do PC, fogo, chuva, aurora e outros
- As cores da capa do álbum que está tocando em qualquer efeito com paleta
- Um efeito com som e outro para quando nada toca, com troca automática
- Reações quando você digita, e uma luz própria para cada tecla
- Barra de volume e tempo de foco na fileira de números
- Luzes diferentes para cada programa

![Aba Sem som, com o efeito de quando nada toca](docs/sem-som.png)

**Teclas**
- Combinações: segure Caps Lock, por exemplo, e I J K L viram setas
- Funções diferentes para tocar, segurar ou dar dois toques
- Atalhos, textos prontos, macros, abrir sites e programas
- Volume de um programa só e botão de microfone
- Uma cola na tela, que mostra o que cada tecla faz enquanto a combinação está ativa e acende, ao vivo, as que você aperta

**Perfis**
- Até 8 perfis, cada um com o próprio efeito, luz de cada tecla, trocas de tecla e macros
- Troca pelo menu, por uma tecla, pelo ícone perto do relógio ou com Ctrl + Alt + Shift + 1 a 8

![Página de perfis](docs/perfis.png)

![Modelos prontos de teclas](docs/modelos.png)

![Cola na tela com Caps Lock segurado](docs/cola.png)

## Instalar

1. Baixe o arquivo `.zip` mais novo em [Releases](../../releases).
2. Extraia em uma pasta sua, como Documentos. Os ajustes ficam nessa mesma pasta.
3. Feche o programa oficial do teclado e abra `Teclume K500-B61.exe`.
4. Confirme o modelo do teclado.

O programa abre no idioma do Windows. Para trocar, clique no globo no alto dos **Ajustes**.

O programa não tem assinatura digital, então o Windows pode mostrar um alerta ao abrir. Baixe só daqui. Se preferir não confiar no arquivo pronto, compile você mesmo.

As trocas de tecla começam desligadas. Fechar a janela deixa o programa perto do relógio; para fechar de vez, clique com o botão direito no ícone e em **Sair**.

**Para remover:** desligue **Abrir com o Windows** nos Ajustes, saia do programa e apague a pasta.

## Bom saber

- **Emergência:** aperte Esc cinco vezes seguidas e todas as trocas de tecla desligam.
- **A tecla FN não pode ser trocada**, porque o teclado não avisa o Windows quando ela é apertada.
- **Efeito sem som:** em **Efeitos**, abra **Sem som** e escolha. O botão com o tempo de espera define o que conta como som: uma saída, só o aplicativo do Spotify ou qualquer programa. Se a troca nunca acontecer com "Uma saída", outro programa pode estar tocando nela; use "Só o Spotify".
- **Jogos online: risco de banimento.** Alguns proíbem macros, repetição rápida e até troca de teclas, e o anti-cheat pode perceber o programa. Confira as regras antes. Em **Por programa** dá para desligar as trocas só em um jogo; para não arriscar, saia do Teclume antes de jogar.
- **Microfone:** o botão corta o microfone no Windows, para todos os programas. No modo "Segurar para falar", ele continua mudo depois de fechar o programa.
- **Textos prontos** ficam salvos sem proteção em `teclas.txt` e `perfis.txt`. Não guarde senhas neles.

## Segurança e privacidade

- **Nada é gravado no teclado.** O programa só envia as cores do modo música, que são temporárias: quando ele fecha, o teclado volta ao efeito salvo. O firmware nunca é tocado.
- **Nada é enviado sem o modelo confirmado**, e só depois de conferir que o canal tem exatamente o formato esperado.
- **As trocas de tecla acontecem no Windows** e só valem com o programa aberto.
- **O programa não usa a internet** e não guarda o que você digita, fora as macros que você grava. O microfone nunca é ouvido.

## Compilar

Precisa do Visual Studio Build Tools 2022 com C++. No PowerShell:

```powershell
& ".\codigo\compilar.bat"
```

O resultado é `Teclume K500-B61.exe`, nesta pasta.

### Pastas do código

- `nucleo`: cores, efeitos (no código, "modos"), ajustes e idiomas
- `entrada`: tela, som, capa do álbum, teclas e uso do PC
- `saida`: envio das cores ao teclado, volume dos programas, microfone e início com o Windows
- `mapeador`: troca de teclas, combinações (no código, "camadas"), macros e perfis (no código, "conjuntos")
- `tela`: janela, controles e a cola na tela
- `conferir*.cpp`: conferências sem abrir a janela (`--conferir`, `--teclas`, `--perfis`, `--som`, `--silencio`, `--idiomas`, `--cola`, `--foto`, `--testar`, `--ouvir`)

Em `--foto`, as páginas vão de 0 a 8: a ordem do menu, com Perfis por último. `perfis3` põe três perfis de exemplo, `menor` usa o tamanho mínimo da janela, `pergunta` mostra a primeira abertura, e `en` ou `es` troca o idioma.

### Se for mudar o código

O único envio ao teclado fica em `codigo/saida/teclado.cpp`. Não acrescente outros comandos nem tire a pergunta do modelo: é isso que protege o teclado de outras pessoas.

Para corrigir uma tradução ou pôr outro idioma, mude `codigo/nucleo/idioma.cpp` e rode `--idiomas relatorio.txt`. Ele passa por todas as páginas e lista os textos sem tradução ou que não cabem.

## Licença

[MIT](LICENSE). Pode usar, mudar e distribuir, sem garantia.
