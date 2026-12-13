# Integração das propostas do RandomX-Cifra

O alvo normal mantém o perfil RXCIFR15, o leitor WAV e o contrato da
variante sem a reserva física R3. A chave principal continua a ser a
escolhida pelo usuário. MPC permanece fora.

## Perfil de revisão

`make -f Makefile.cifra revisoes` compila o perfil cumulativo em
`revisoes/rxcifr17/build-cifra/randomx-cifra`. As propostas #07–#16 e
#18–#27 estão na árvore desse perfil, com as suas equações, testes e
contratos. A árvore tem como referência o
[commit de revisão reconciliada](https://github.com/pedrotavaresbj42-gif/Random-x-cifra/commit/58acc5ba9d2efe60ec30e61dc2b2db4c1d5d327658ec979d85776719956c03c5).
O histórico reconciliado contém dependências e outros trabalhos de
suporte; não os promove à distribuição padrão.

O executável de revisão **não substitui** o executável normal, seus
arquivos não são incluídos pelo instalador normal, e não existe fallback
automático entre eles. A origem exige, entre outros controles,
SHSTK/CET em execução, reserva DMA qualificada, política de CPU/SMT,
qualificação TPM apropriada e isolamento de memória/estado. No caminho
de VM da revisão original, a política exige atestação SEV-SNP, não TDX.
O alvo normal mantém a integração WAV da #28; o perfil de revisão
gera RXCIFR17, com grafo e envelope próprios. Não misture os binários,
os perfis de implantação ou os diários de IV, nem alterne o executável
depois de criar arquivos sem confirmar compatibilidade de leitura.

A separação é deliberada: substituir a linha normal por esse perfil mudaria
o formato, deixaria ambientes atuais sem admissão e mudaria a variante
distribuída. Incorporar as proteções de revisão ao mesmo caminho de
execução sem essas mudanças é trabalho diferente desta integração de
árvores. A compilação e fixtures de software não provam cobertura de
hardware, DMA, firmware, memória física nem criptoanálise.

## Propostas novas na linha padrão

- [#29](README-GPU-29.md): perfil de KDF opcional e autenticado. O
  perfil usual continua igual; está em aberto a avaliação criptoanalítica
  e de hardware do modo experimental.
- [#30](README-TPM-PCR-30.md): auxiliar local para selar a chave
  escolhida, salt ou pepper conforme PCRs de boot. Não gera a chave
  principal e não troca o formato. Não implementa atestação remota
  EK/AK, detecção SMM ou bloqueio NV automático; o TPM físico permanece
  sem validação nesta execução.
