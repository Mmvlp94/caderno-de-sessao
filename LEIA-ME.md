# Meia Noite Caderno (VST3)

Plugin da Meia Noite Produções para guardar os comentários do cliente presos ao tempo da música, dentro do próprio projeto da DAW.

## Como usar

1. Coloque o plugin em qualquer trilha (o ideal é o master). O áudio passa **intacto**: nenhuma amostra é alterada e a latência é zero.
2. Toque a música, escreva o comentário e aperte **Enter**. A nota fica marcada com o tempo atual.
3. Marque o círculo quando resolver. A barra de progresso mostra quantas faltam.
4. Durante o play, a nota do trecho que está tocando fica destacada.
5. Dê **duplo clique** numa nota para editar o texto (apagar todo o texto remove a nota).

## WhatsApp

- **COLAR DO WHATSAPP:** copie a mensagem do cliente e clique. Cada linha vira uma nota, e os tempos no início das linhas são reconhecidos: `0:45`, `1:02 -`, `[2:10]`, `1m20s`, `1:02:30`. O cabeçalho "[data] Nome:" é ignorado.
- **COPIAR LISTA:** copia todas as notas com ✅/⬜ para mandar ao cliente.

Tudo é salvo no projeto da DAW: salvou o projeto, salvou as notas.

Fontes: Bebas Neue e Inter (SIL Open Font License). Código sob AGPLv3 (JUCE na licença gratuita).
