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

## Camada adicional de acesso

O [README-ACESSO.md](README-ACESSO.md) descreve o envelope AWS KMS,
a liberação de DEK para Nitro via atestação, a camada CP-ABE opcional e
o cofre S3 com tokens opacos. Essas rotas não substituem a chave
principal nem modificam RXCIFR15. Os testes de execução e a configuração
de serviços reais foram adiados.

A política do KMS pode revogar novas liberações, não apagar cópias já
exportadas. O código de atestação cobre a entrega da DEK, não a execução
integral do núcleo dentro de um enclave. MPC permanece separado:
reconstruir na memória protegida, como Shamir faz neste CLI, não é
descriptografia distribuída sem reconstrução.
