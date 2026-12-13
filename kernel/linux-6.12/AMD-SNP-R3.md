# Candidato AMD SEV-SNP para a ABI R3

**Implementada a camada de guardas do convidado. A admissão de páginas
continua bloqueada sem um provedor físico qualificado.** Este patch não
habilita R3 em uma VM SNP disponível comercialmente. O candidato não
prova todas as rotas DMA de uma placa ou provedor e não foi validado
em hardware. A variante sem R3 permanece separada e não ganha
certificação R3 por executar em SNP.

## Mudanças implementadas

- Acrescente `amd-snp-r3-guards.patch` **depois** de
  `iommu-rx-pool.patch` e `dma-lease.patch` em Linux 6.12.
  Habilite `CONFIG_IOMMU_RX_DMA_AMD_SNP` no kernel de desenvolvimento
  com suporte AMD Mem Encrypt; não combine com o backend Intel PMR
  na mesma compilação. A ABI `/dev/rxcifra-dma` é a mesma. Esse
  Kconfig **não** desbloqueia a reserva.
- O backend verifica a execução em convidado SNP, geometria válida e
  inclusão inteira na reserva de RAM `rxcifra`. Trava o contador e
  as transições internas. O mapeamento de empréstimo AMD preserva o
  atributo criptografado. O caminho ordinário de conversão recusa
  compartilhamento de páginas da reserva, inclusive aliases vmalloc.
  A chamada interna legada sem retorno de erro interrompe o guest
  **antes** de invalidar a página se uma conversão proibida chegar
  até ela. A guarda de início de boot vale após a reserva existir;
  ela não substitui a prova do estado inicial.
- O verificador da linha `SEV-SNP` com R3 acrescenta, depois da
  validação da assinatura e da política, as precondições de laudo:
  versão 3, VMPL0, bit reservado obrigatório, `PAGE_SWAP_DISABLE`,
  sem debug, migração, CXL permitido ou `TIO_EN`. O filtro reduz a
  superfície admitida. Não prova proteção por página nem é código que
  atribua validade a um laudo não autenticado. O backend físico ainda
  precisa demonstrar a configuração dos dispositivos reais.
- O código comum não divulga páginas antes de `pin`. Em `unpin`,
  a limpeza aleatória e com zeros continua no driver comum, inclusive
  no retorno após o último descritor/VMA. Falha mantém a reserva
  indisponível. Não há fallback para `mlock` ou `memfd_secret`.

## Fronteira não implementada

As funções internas **`rx_snp_r3_hw_protect`** e
**`rx_snp_r3_hw_release`** retornam `-EOPNOTSUPP` por padrão.
Não são exportadas para módulos ou userspace, nem aceitam confirmação
do operador por flag. Para usá-las, falta um provedor interno vinculado
a uma plataforma específica que comprove e sustente ao mesmo tempo:

1. Estado RMP privado e estável do backing físico de todas as páginas
   emprestadas, sem conversão, relocação ou mapa DMA antigo utilizável.
2. Cobertura de todos os caminhos físicos, com IOMMU/SNP aplicados
   sem identidade ou bypass; dispositivos e topologia não observáveis
   pelo convidado precisam de garantia de plataforma separada.
3. Imutabilidade da exclusão até a limpeza e o fim das referências,
   inclusive mudanças de energia, hotplug, encerramento forçado e
   falhas. Na ausência dessa garantia a reserva não é liberada.

Matematicamente, para P o conjunto de páginas físicas emprestadas e
M(t) o alcance agregado de leitura/escrita de todos os dispositivos,
é necessário P ∩ M(t) = ∅ o tempo todo, incluindo o intervalo de
limpeza. O filtro de laudo restringe estados de lançamento e a guarda
barra transições do guest; **nenhum deles mede M(t)**. O invariante
completo é o de [EQUACOES-DMA-EXCLUSION-CONTRACT.md](../../EQUACOES-DMA-EXCLUSION-CONTRACT.md).

## Referências e verificações

- [ABI AMD SEV-SNP](https://www.amd.com/content/dam/amd/en/documents/developer/56860.pdf), política de lançamento, plataforma e estados RMP.
- [Especificação da IOMMU AMD](https://www.amd.com/content/dam/amd/en/documents/processor-tech-docs/specifications/48882_IOMMU.pdf), suporte SNP.
- [API SEV Guest do Linux](https://docs.kernel.org/virt/coco/sev-guest.html), firmware e relatórios.

O teste C da geometria e o teste C++ dos campos do laudo são sintéticos.
Compilar os objetos do kernel, aplicar o patch e passar nesses testes
não é validar DMA físico, orquestração de snapshots, reconfiguração do
host ou uma execução da cifra num guest qualificado.

Nesta revisão foram compilados, em Linux 6.12, os objetos
`rx-snp-r3.o`, `rx-dma-lease.o`, `mem_encrypt_amd.o` e `core.o`.
A ligação relocável confirma os hooks fortes de pin/unpin e os hooks
de prova fracos e bloqueados por padrão. Também passaram os testes
locais da geometria, precondições do laudo e fixtures SNP/canal.
Não foi feito boot, empréstimo em hardware nem liberação de segredo.
