# Custódia da chave escolhida pelo usuário

A proposta descreve soluções com fronteiras de confiança diferentes.
Nenhuma chave principal é gerada pelo TPM, HSM, enclave ou KMS.
A entrada é sempre a chave de 1.280 bytes escolhida/preparada pelo usuário.

## Implementado: Shamir no CLI

Exemplo de divisão 3 de 5, usando um prefixo novo:

```sh
randomx-cifra key-split --key chave.bin --threshold 3 --shares 5 --out-prefix lote
randomx-cifra unlock --in arquivo.rxc --out recuperado --target arquivo.target \
    --key-share lote.1.rxshare --key-share lote.3.rxshare --key-share lote.5.rxshare
```

O `seal` também aceita as cotas. `--key` e `--key-share` são mutuamente
exclusivos. A CLI exige exatamente K cotas distintas do mesmo conjunto.
A reconstrução ocorre em memória protegida e não grava uma chave montada.
A chave de entrada não é apagada nem alterada. Guarde as cotas em domínios
independentes. Quem subjuga o processo durante uma reconstrução ou já
tem a chave completa não precisa das cotas. Os requisitos de pepper,
target, TPM, logind e R3 da variante não mudam.

Para cada byte b da chave, sorteiam-se independentemente coeficientes
A₁,…,Aₖ₋₁ pelo CSPRNG local e distribui-se f_b(x)=b+ΣAᵢxⁱ para cada
x∈{1,…,N}. A operação é em GF(2⁸) com polinômio 0x11B; o valor original
é f_b(0) por interpolação de Lagrange. O formato RXSHARE1 contém o
limiar, o total, o índice, um byte reservado, um identificador aleatório
de 16 bytes e 1.280 bytes da avaliação. O identificador evita misturar
lotes por engano; **não autentica uma cota**. O contêiner já autenticado
rejeita uma chave resultante errada. O formato RXCIFR15/WAV não muda.

Isso é **custódia K-de-N**, não é MPC nem revogação retroativa. O usuário
que escolher preservar uma cópia integral pode continuar a usar `--key`.

## Implantação ainda não implementada

1. **Execução isolada:** a próxima integração candidata é um processo
   atestado que recebe a chave já escolhida pelo operador via canal de
   sessão autenticado e cifrado de ponta a ponta. Processar dentro do
   enclave, e não mandar a chave ou o texto claro ao host comum. Validar
   separadamente a ABI R3, TPM, memória e ciclo de vida no ambiente real.
2. **KMS:** preferir uma camada externa com chave de dados separada da chave
   principal. O KMS embrulha o segredo dessa camada; a aplicação só
   recebe a liberação mediante autorização e, quando exigido, atestação.
   O serviço precisa do IAM, credenciais e política aprovados. Revogação
   bloqueia pedidos futuros; não apaga segredos ou textos já copiados.
3. **MPC:** desenhar com protocolo e implementação auditados para o cálculo
   distribuído escolhido. Dividir a chave e remontá-la em um processo
   não cumpre a propriedade de descriptografia sem reconstrução.
4. **ABE:** escolher esquema auditado e uma autoridade de atributos. Política
   de época e renovação online ajudam com revogação; atributo estático
   já emitido não passa a expirar sozinho para um destinatário offline.
5. **Tokenização:** serviço de cofre com armazenamento protegido, identidade,
   autorização de troca, auditoria e política de expiração. Um token
   opaco referencia o objeto no cofre em vez de carregar uma cópia
   cifrada. Não é uma propriedade do arquivo RXCIFR15 sozinho.

A camada de autorização KMS e o cofre online são documentados em [README-ACESSO.md](README-ACESSO.md).
