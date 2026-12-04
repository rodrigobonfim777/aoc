; ESCOLHE O GUARDA A PASSA O ENDEREÇO
; Atualiza a patrulha a cada tick, mesmo com a dupla parada.
; Posicao logica so e confirmada ao terminar a transicao visual.
atualizar_guarda:
 ; EAX devolve 0 se não houver guarda ou se nada pedir redesenho.
 xor eax,eax
 cmp dword [pos_guarda],-1               ; -1 significa que não tem guarda
 je .sem_guarda
 pushad                                  ; salva os registradores na pilha
 mov ebp,pos_guarda
 call atualizar_um_guarda                ; chama outra rotina que atualiza o guarda
 ; popad lê EAX deste lugar na pilha: grava ali o pedido de redesenho.
 mov [esp+28],eax
 ; Se houver segundo guarda, reúne o pedido de redesenho dos dois com OR, mas não implementamos dois guardas
 cmp dword [pos_guarda_extra],-1
 je .fim
 mov ebp,pos_guarda_extra
 call atualizar_um_guarda
 or [esp+28],eax
.fim:
 popad
.sem_guarda:
 ret


atualizar_um_guarda:
 ; EBP aponta para um bloco guarda. A dword na pilha é um sinal local:
 ; vale 1 se um passo terminou nesta chamada e precisa aparecer na tela.
 push dword 0                            ; redesenha tambem se o guarda acabou de parar
 cmp dword [estado],0                    ; consulta o estado da partida pra avançar o guarda
 jne .parado
 cmp dword [ebp+guarda.quadros],0        ; quanto falta pra acabar o passo
 je .iniciar
 dec dword [ebp+guarda.quadros]          ; dec diminui o contador se não estiver em 0
 jnz .transicao                          ; parte do guarda se movendo
 ; O guarda só ocupa o destino para a lógica após o último quadro do passo.
 mov eax,[ebp+guarda.destino]            ; confirma a nova casa
 cmp eax,[ebp+guarda.origem]
 ; SETNE grava 1 se a origem e o destino forem diferentes, senão 0.
 setne byte [esp]
 mov [ebp+guarda.pos],eax                ; salva a nova posição em guarda_pos
.iniciar:
 ; Primeiro testa captura na casa confirmada. Só então planeja outro passo.
 call verificar_captura_guarda           ; confere se o personagem está na mesma casa
 cmp dword [estado],0
 jne .mudou
 mov eax,[ebp+guarda.pos]
 mov [ebp+guarda.origem],eax
 mov [ebp+guarda.destino],eax
 call perseguir                          ; achando caminho, grava a proxima casa
 mov eax,[ebp+guarda.destino]            ; le o destino escolhido
 sub eax,[ebp+guarda.origem]             ; usado pra saber a direção do desenho
 ; A diferença entre índices indica para onde o sprite deve virar.
 jz .duracao
 call direcao_do_deslocamento
 mov [ebp+guarda.direcao],ecx            ; guarda a direção pro desenho
.duracao:
 mov dword [ebp+guarda.quadros],QUADROS_GUARDA ; contador recebe 28
.transicao:
 ; Um destino diferente da origem indica animação em andamento.
 mov eax,[ebp+guarda.origem]
 cmp eax,[ebp+guarda.destino]            ; ve se a origem e destino são iguais
 je .parado
.mudou:
 add esp,4
 mov eax,1                               ; devolve 1 para pedir redesenho
 ret
.parado:
 ; Retira a dword local e devolve o sinal até quando o guarda acabou de parar.
 pop eax
 ret

; Compara as casas dos jogadores com a posição lógica do guarda.
; Passa a causa em EAX para encerrar_derrota: 1 = Pilantra, 2 = Patife.
verificar_captura_guarda:
 mov eax,[ebp+guarda.pos]                ; le a casa do guarda
 cmp eax,[homem]                         ; compara com a casa do pilantra
 je .homem
 cmp eax,[mulher]
 jne .fim                                ; caso ninguem for pego
 mov eax,2                               ; motivo 2 pegou a mulher
 jmp encerrar_derrota                    ; rotina da derrota
.homem:
 mov eax,1
 jmp encerrar_derrota
.fim:
 ret                                     ; volta pra atualizar um guarda

; Busca em largura: cada casa entra uma vez na fila. O primeiro ladrao
; encontrado e o mais proximo pelos corredores. Planeja o destino, sem antecipar a captura.
perseguir:
 ; anterior[casa] guarda de onde chegamos. Zero indica uma casa não visitada;
 ; a casa de índice zero é parede e não entra na fila.
 mov edi,anterior
 mov ecx,COLS*ROWS
 xor eax,eax                             ; eax vira 0
 rep stosd                               ; grava ECX dwords iguais a EAX a partir de EDI
 mov eax,[ebp+guarda.pos]
 ; A raiz é a própria casa do guarda. Marcá-la impede que volte à fila.
 mov [anterior+eax*4],eax                ; marca a casa do guarda como visitada
 mov [fila],eax
 xor esi,esi                             ; indice da proxima casa a consultar
 mov edi,1                               ; indice da proxima vaga livre
.consultar:
 ; ESI indica a próxima leitura e EDI a próxima vaga. Se forem iguais,
 ; tudo já foi lido e o destino continua sendo a casa atual.
 cmp esi,edi                             ; verifica se chegou a primeira vaga livre
 je .fim                                 ; se sim, acabou a fila
 mov ebx,[fila+esi*4]
 inc esi
 cmp ebx,[homem]                         ; verifica se é a casa do pilantra
 je .caminho                             ; se sim, volta por esse caminho
 cmp ebx,[mulher]
 je .caminho
 xor ecx,ecx                             ; o laço seguinte testa os quatro vizinhos de EBX
.vizinho:
 mov eax,[direcoes+ecx*4]
 add eax,ebx
 cmp dword [anterior+eax*4],0            ; verifica se a vizinha está sem marca
 jne .proximo                            ; se foi visita, vai pra outra direção
 mov dl,[mapa+eax]                       ; um caractere por casa, portanto sem *4
 bloquear_casa_solida dl,.proximo        ; pula se o simbolo for uma casa sólida
 ; O guarda evita armadilhas. Porta E exige B ligada e grade G exige A.
 cmp dl,'T'                              ; ve se é uma armadilha
 je .proximo                             ; se for, ignora ela
 cmp dl,'E'                              ; verifica se é a porta
 jne .grade                              ; se for outro simbolo, ve se é a grade
 test dword [chaves],2                   ; testa a alavanca B
 jz .proximo                             ; se a porta estiver fechada, rejeita ela
 jmp .enfileirar                         ; se a porta esta aberta, aceita a casa
.grade:
 cmp dl,'G'
 jne .enfileirar                         ; se nao for a grade, ela ja passou pelos testes
 test dword [chaves],1                   ; testa a alavanca A
 jz .proximo                             ; com A desligada, ignora a grade
.enfileirar:                             ; com A ligada, coloca na fila
 ; Marca antes de inserir, para não repetir uma casa por outro caminho.
 ; EBX é a casa atual, EAX é a vizinha. Ex.: EBX=40, EAX=41, EDI=3
 ; grava anterior[41]=40 e fila[3]=41. fila[3] fica a 12 bytes da base.
 mov [anterior+eax*4],ebx                ; registra de qual casa veio
 mov [fila+edi*4],eax                    ; coloca a vizinha na proxima vaga livre
 inc edi
.proximo:
 inc ecx                                 ; passa pra proxima direção
 cmp ecx,4                               ; ve se testou os 4 vizinhos
 jb .vizinho                             ; se ecx é menor que 4, testa outro vizinho
 ; só depois dos quatro vizinhos retira outra casa
 jmp .consultar                          ; le a proxima casa da fila
.caminho:
 ; Volta pelo caminho encontrado até achar a primeira casa após o guarda.
 ; Só essa casa se torna o próximo destino.
 mov eax,[anterior+ebx*4]                ; le a de onde a busca chegou
 cmp eax,[ebp+guarda.pos]                ; verifica se a casa anterior é a do guarda
 je .avancar                             ; se sim, esse é o primeiro passo
 mov ebx,eax                             ; se não, volta uma casa no caminho
 jmp .caminho                            ; repete o loop
.avancar:
 ; Planejar não captura: atualizar_um_guarda confirma a casa ao fim do passo.
 mov [ebp+guarda.destino],ebx            ; grava a casa escolhida como destino
.fim:
 ret                                     ; volta pra atualizar_um_guarda
