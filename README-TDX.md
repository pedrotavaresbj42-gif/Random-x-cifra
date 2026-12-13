# Executar a cifra inteira no domínio confidencial Intel TDX

**Integração candidata, não validada em hardware.** O Intel TDX isola
uma VM Linux inteira, não um processo Nitro. A camada anterior
`randomx-cifra-access --nitro` continua separada: ela atesta a entrega
da DEK do envelope, não o núcleo. O Nitro Enclaves não fornece o
armazenamento persistente próprio que este seal exige para o diário.
Esta implantação não remove TPM, diário, keyring, #17, proteção de
memória, entropy HTTPS, nem R3. Também não inclui MPC.

O cliente espera uma prova assinada que combine com a imagem e com a
conexão. Só depois entrega a **chave principal escolhida pelo usuário**,
o arquivo e o target ou ficha de IV, via TLS 1.3. O processo que roda
**dentro do guest** chama o binário nativo `seal` ou `unlock`:
Argon2id, RandomX, Feistel, CTR, autenticação, padding e, quando
solicitado, WAV permanecem dentro dele. O cliente nunca chama a cifra
local em caso de erro. O resultado e o target, ou o texto recuperado,
saem apenas no mesmo canal autenticado, para o cliente autorizado.

## Pré-requisitos e fronteira de confiança

- Use uma VM TDX com geração de quote suportada pelo TDX Guest Linux
  (ConfigFS TSM), CPU e memória suficientes, boot sem DEBUG e sem swap.
  A imagem precisa ter systemd-logind, keyring Linux, OpenSSL e a cifra
  já compilada, Python 3.10+ com `cryptography` para o serviço. Instale
  a variante correta em `/usr/local/bin/randomx-cifra` dentro do guest.
- **Meça o que importa.** O binário da cifra, esse serviço, suas
  dependências, configuração e CAs precisam estar em imagem somente
  leitura autenticada (por exemplo, raiz dm-verity ligada a um UKI
  medido), não em disco de boot mutável entregue pelo host. Distribua
  MRTD, RTMR0–RTMR3 e TDATTRIBUTES esperados por canal confiável obtidos
  na preparação dessa imagem. Não copie os valores oferecidos pelo
  próprio host no primeiro acesso. Não dê root a terceiros dentro da VM.
- Prepare `go-tdx-guest` com código revisado/pinado pelo operador:
  programa [attest](https://github.com/google/go-tdx-guest/tree/main/tools/attest)
  como `/usr/local/libexec/rxc-tdx-attest` no guest e
  [check](https://github.com/google/go-tdx-guest/tree/main/tools/check)
  como `/usr/local/libexec/rxc-tdx-check` no cliente de confiança.
  Este código usa o contrato de flags com `check_crl`, `get_collateral`,
  `report_data` (interface documentada no release v0.3.1). O verificador consulta
  o collateral Intel e não prossegue se não puder verificar.
- O guest precisa de um TPM ou vTPM confiável, **provisionado com
  contador NV**, para `seal`. A cotação TDX sozinha não atesta nem
  transforma um dispositivo TPM remoto/hostil em um contador confiável;
  confirme a proteção, persistência e resistência a rollback no seu
  provedor, e prepare o índice seguindo `TPM-COUNTER.md`. A R3 ainda
  depende de `/dev/rxcifra-dma` e sua implantação no kernel. TDX
  sozinho não substitui esse contrato. Não há provisão automática de R3
  nem alegação de que a variante com R3 roda em toda VM TDX.
- O guest precisa de HTTPS até `csprng.xyz` para `seal`, inclusive
  com salt fornecido, pelas regras de padding atuais. A camada
  KMS/ABE/S3 não é invocada por esse CLI nem substitui o IV, o pepper
  ou a verificação da imagem. Não coloque a chave do usuário dentro
  da imagem nem publique chaves, peppers ou certificados privados.
- Este serviço protege dados **em uso** do host; não impede indisponibilidade
  induzida pelo operador do host, nem garante renovação ou antirrollback
  de estado externo. Memória de trabalho e arquivos temporários do job
  ficam em `tmpfs` privada, com swaps recusados. O worker mantém uma
  trava de logind durante recepção, operação, envio e limpeza; a trava
  não governa desligamento forçado da infraestrutura. O wrapper Python
  não promete zeragem de todos os buffers transitórios.

## Preparar o serviço no guest medido

1. Instale o CLI TDX em `/usr/local/bin/randomx-cifra-tdx`. Use os
   exemplos em `deployment/tdx` para criar um serviço com usuário
   dedicado não-root `rxcifra-tdx`, configurando a CA que **só** emite
   certificados de cliente do serviço (EKU clientAuth), a chave
   pública da autoridade RXCIFR15 e, se usar init, a impressão
   SHA-256 DER do certificado administrador. As credenciais privadas
   dos clientes não ficam na imagem. Configure a conta para criar
   quotes TDX, abrir os dispositivos necessários, usar o keyring,
   obter a trava logind e bloquear memória; nunca exponha o dispositivo
   de quote a processos não confiáveis no guest.
2. Para habilitar `seal`, aponte para **um único diário por instância
   ativa**, numa área persistente protegida do guest, modo 0600,
   propriedade da conta do serviço. Importe seu diário existente ou,
   **só para uma instalação e atribuições de IV inéditas**, inicialize
   uma única vez com os oito bytes ASCII `RXIVLG11`. Não recrie o
   diário na falta do arquivo. Não use volume compartilhado com o
   host; use armazenamento autenticado, protegido de rollback, sem
   clonagem/restauração antiga que reutilize atribuições. O serviço
   recusa arquivo ausente. Se esse pré-requisito não existe,
   não habilite `seal` (omita `--iv-state`).
3. Use rede privada, firewall e acesso apenas a clientes aprovados.
   Renove a lista de clientes por meio da política da imagem/CA.
   O listener serial tem limitação de sessão: não o exponha na
   internet. Com `--bind 127.0.0.1`, use encaminhamento TCP bruto,
   sem terminar o TLS no host. Inicie o serviço dentro do guest.
4. Faça `init` usando o certificado administrativo fixado, política
   assinada e pepper escolhidos previamente. O serviço usa a
   autoridade pública embutida na imagem e entrega o pepper por
   pipe ao `security-init`; o keyring que armazena o pepper é o
   do guest. Após reboot, restaure a política **vigente**, não um
   piso antigo. `advance` exige a mesma autorização administrativa.

## Usar do cliente Linux

Passe sempre a configuração de confiança obtida fora do host:

```bash
conf=(--host "$HOST" --port 8443 --client-cert cliente.crt --client-key cliente.key \
      --mr-td "$MRTD" --rtmr "$RTMR0" "$RTMR1" "$RTMR2" "$RTMR3" \
      --td-attributes "$TDATTRIBUTES")
randomx-cifra-tdx init "${conf[@]}" --policy politica.bin --pepper pepper.bin
randomx-cifra-tdx seal "${conf[@]}" --in original --key minha-chave.bin \
    --iv-user usuario.iv --out-dir cifrado
randomx-cifra-tdx unlock "${conf[@]}" --in cifrado/sealed.rxc --key minha-chave.bin \
    --target cifrado/sealed.target --out-dir aberto
```

Para WAV, passe `--cover-wav cobertura.wav` ao cifrar, o resultado será
`sealed.wav`. `init` usa certificado de **administrador**; `seal` e
`unlock` podem usar outro certificado cliente. Operações usam a chave
integral do usuário, não cotas na rede. Resultados são publicados
juntos num diretório novo, sem sobrescrever outro. Nenhuma migração
de formato é necessária; o host intermediário vê volumes e timing,
não o conteúdo.

## Vínculo da sessão

O cliente gera um desafio uniforme de 32 bytes. Para o certificado
efêmero DER C do servidor, exige
`REPORTDATA = SHA-512("RandomX-Cifra/tdx-tls/1\x00" || desafio || SHA-256(C))`.
O verificador valida assinatura, revogação e estado da TCB pelos
dados Intel, compara MRTD, os quatro RTMRs e TDATTRIBUTES e rejeita
DEBUG. O cliente então exige C como âncora temporária e verifica
que o peer TLS possui a chave correspondente. O servidor também
verifica o certificado do cliente antes de receber a chave ou os
dados. Quote antigo, prova de outra imagem ou outra chave TLS não
liberam dados.
