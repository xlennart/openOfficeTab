# openOfficeTab

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [Français](README.fr.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · **Português (Brasil)**

**Guias de documentos no estilo do navegador para Word, Excel e PowerPoint.**

Gratuito e de código aberto (MIT). Funciona no Office para desktop de 32 ou 64 bits em Windows de 64 bits. A central de gerenciamento é de 64 bits.

[Baixar v0.4.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.4.0) · [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.4.0) · [Notas da versão](docs/release-notes-v0.4.0.md)

Grupos de abas recolhíveis que podem ser fixados e reabertos, e uma central de gerenciamento reformulada.

Na versão 0.3.2, a barra de abas pode ser encaixada à esquerda ou à direita, redimensionada e recolhida. Se a opção estiver ativa, ela aparece temporariamente ao passar o mouse pela borda da janela. A central de gerenciamento reúne as opções de abas e permite exportar e importar configurações em JSON. No Word, a cor da barra acompanha o fundo da área de trabalho nos modos compatíveis.

## Instalação e atualização

**WinGet (Gerenciador de Pacotes do Windows):** o ID do pacote do openOfficeTab é `xlennart.openOfficeTab`. Salve os documentos e feche o Word, Excel e PowerPoint antes de instalar ou atualizar. Quando o pacote estiver disponível na sua fonte do WinGet, execute o comando correspondente abaixo. As versões no WinGet podem chegar depois do GitHub Releases; se o pacote ou a versão mais recente ainda não estiver disponível, use a instalação manual abaixo.

```powershell
winget install --id xlennart.openOfficeTab -e
winget upgrade --id xlennart.openOfficeTab -e
```

**Instalação manual:**

1. Salve seus arquivos e feche o Word, Excel, PowerPoint e a central de gerenciamento do openOfficeTab.
2. Execute `openOfficetab-0.4.0-setup-x64.exe` e selecione os componentes do Office. Se baixar o ZIP, extraia todos os arquivos e execute `Install.cmd`.
3. Reabra um documento no Office. A barra de guias aparece abaixo da faixa de opções. O instalador escolhe o suplemento de acordo com a arquitetura do Office.
4. Para desinstalar, use a central de gerenciamento ou execute `Uninstall.cmd` na pasta extraída. As configurações e os logs são mantidos por padrão.

Compare o SHA-256 do instalador com o arquivo `SHA256SUMS.txt` da versão.

```powershell
Get-FileHash .\openOfficetab-0.4.0-setup-x64.exe -Algorithm SHA256
```

## Como usar

- Clique em uma guia para trocar de documento, arraste para reordenar e use o botão do meio para fechar. Clique em **＋** para criar um documento.
- Clique com o botão direito em uma guia e selecione **Ordenar este grupo por nome de arquivo**. A ordenação vale apenas para o grupo atual. Números no fim do nome seguem a ordem 1, 2, 10.
- Quando há muitas guias, elas passam a ocupar várias linhas. Arraste a borda direita de uma guia para ajustar sua largura. A central de gerenciamento oferece rolagem em uma linha, paletas da barra separada e atalhos de teclado.
- A faixa de opções e o menu da guia permitem mover documentos para janelas independentes. Adicione documentos do Word, Excel e PowerPoint manualmente ao mesmo grupo durante a sessão atual.
- Apresentações PPTX comuns e Strict podem permanecer abertas durante a renomeação. Outros formatos compatíveis podem ser reabertos e perder o histórico de desfazer.

## Idioma da interface

Na central de gerenciamento, escolha **Português (Brasil)** ou a configuração de idioma do Windows. O instalador, o suplemento do Office e a janela de atualização usam a mesma preferência. Nomes reais de arquivos, caminhos e conteúdo dos documentos mantêm o texto original.

Idiomas diferentes do chinês simplificado, inglês e francês podem apresentar texto cortado, quebras de linha estranhas ou erros de tradução. Informe o idioma e a página ou o menu afetado. Uma captura de tela ajuda a identificar o problema.

[Relatar um problema](https://github.com/xlennart/openOfficeTab/issues/new?template=bug_report.yml) · [Guia de instalação (English)](docs/installation.en.md) · [MIT](LICENSE)
