; Espaço tenta resgatar, acionar alavancas, coletar a joia e verificar a saída.
; Cada rotina só muda o estado se suas próprias condições forem atendidas.
interagir:
 ; No bônus, Espaço segue direto para a coroa. Nas outras fases, limpa o aviso anterior e tenta resgate, alavancas, coleta e fuga nessa ordem.
 cmp dword [fase],FASE_BONUS
 je recolher_coroa
 mov dword [aviso_coleta],0
 call resgatar
 ; Passe a posição de cada personagem em EAX para a mesma rotina.
 mov eax,[homem]
 call acionar_alavanca
 mov eax,[mulher]
 call acionar_alavanca
 call coletar_diamante
 ; A fuga é a última ação. Seu RET encerra também o tratamento de Espaço.
 jmp verificar_fuga

; No bônus não há porta de fuga. A coroa usa a condição de lados da dupla.
; Com um personagem de cada lado, grava a vitória (estado 2).
recolher_coroa:
 call dupla_ao_lado_diamante
 test eax,eax
 jz .fim
 mov dword [estado],2
.fim:
 ret

; Qualquer um dos dois personagens pode acionar A ou B.
; EAX = posicao do personagem. Alcanca a alavanca a esquerda, direita ou abaixo:
; assim, o personagem pode estar ao lado ou no bloco acima dela.
acionar_alavanca:
 mov ecx,1
.vizinho:
 ; Cada deslocamento ocupa 4 bytes. A posição somada ao deslocamento
 ; dá em EDX o índice do vizinho. Cada casa ocupa 1 byte em mapa.
 mov edx,eax
 add edx,[direcoes+ecx*4]
 ; Procura os símbolos de A e B. OR liga o bit mesmo se ele já estiver ligado.
 cmp byte [mapa+edx],'a'
 je .a
 cmp byte [mapa+edx],'b'
 jne .proximo
 ; OR mantém as alavancas já acionadas: A = 01b, B = 10b.
 or dword [chaves],2
 jmp .proximo
.a:
 or dword [chaves],1
.proximo:
 ; Passe ao próximo deslocamento até visitar os índices 1, 2 e 3.
 inc ecx
 cmp ecx,4
 jb .vizinho
 ret

; So o parceiro livre pode soltar a algema, de uma casa vizinha (sem diagonais).
resgatar:
 mov eax,[homem]
 mov edx,[mulher]
 ; 1 indica Pilantra preso. Com 2, a Patife está presa e XCHG troca os papéis.
 ; Com 0 ou 3, não há um preso acompanhado de um parceiro livre.
 cmp dword [presos],1
 je .procurar
 cmp dword [presos],2
 jne .fim
 ; O laço sempre usa EAX para o preso e EDX para quem pode resgatar.
 xchg eax,edx
.procurar:
 ; Começa no índice 0 para testar as quatro vizinhas do preso.
 xor ecx,ecx
.vizinho:
 mov ebx,eax
 add ebx,[direcoes+ecx*4]
 cmp ebx,edx
 je .libertar
 inc ecx
 cmp ecx,4
 jb .vizinho
.fim:
 ret
.libertar:
 ; A casa volta a ser piso. O reinício restaura a armadilha do mapa original.
 mov byte [mapa+eax],'.'
 mov dword [presos],0
 ret

; A joia so e recolhida por Espaco, um personagem em cada lateral, em qualquer ordem.
; Só aceita a tentativa durante a partida, com os dois livres e a joia na vitrine.
coletar_diamante:
 cmp dword [estado],0
 jne .fim
 cmp dword [presos],0
 jne .fim
 cmp dword [diamante_coletado],0
 jne .fim
 call dupla_ao_lado_diamante
 test eax,eax
 jz .faltam_personagens
 ; Registra a coleta. O desenho usa a marca para mostrar a vitrine vazia.
 mov dword [diamante_coletado],1
.fim:
 ret
 ; ESI leva o endereço do texto para a rotina que decide se ele aparece.
.faltam_personagens:
 mov esi,coleta_posicione_dupla
 jmp avisar_coleta

; Explica uma tentativa frustrada apenas quando alguem esta junto da joia.
; Basta um personagem em uma das duas laterais para guardar o aviso.
avisar_coleta:
 cmp dword [homem],COLS+8
 je .mostrar
 cmp dword [homem],COLS+10
 je .mostrar
 cmp dword [mulher],COLS+8
 je .mostrar
 cmp dword [mulher],COLS+10
 jne .fim
.mostrar:
 mov [aviso_coleta],esi
.fim:
 ret

; O diamante está na linha 1, coluna 9. Devolve 1 se os dois lados
; (colunas 8 e 10) estiverem ocupados, em qualquer ordem.
dupla_ao_lado_diamante:
 mov eax,[homem]
 mov edx,[mulher]
 ; Compare primeiro o Pilantra (EAX) e depois a Patife (EDX).
 ; COLS + coluna é o índice da casa na linha 1.
 cmp eax,COLS+8
 je .pilantra_esquerda
 cmp eax,COLS+10
 jne .nao
 cmp edx,COLS+8
 je .sim
 jmp .nao
.pilantra_esquerda:
 cmp edx,COLS+10
 jne .nao
.sim:
 ; O chamador recebe em EAX 1 para sim ou 0 para não.
 mov eax,1
 ret
.nao:
 xor eax,eax
 ret

; A fuga tambem exige Espaco: ambos livres, na porta aberta ou ao lado dela.
; Confere a partida ativa, a joia coletada e os dois personagens livres.
verificar_fuga:
 cmp dword [estado],0
 jne .fim
 cmp dword [diamante_coletado],1
 jne .fim
 cmp dword [presos],0
 jne .fim
 ; TEST consulta o bit 1 (alavanca B) sem modificar chaves.
 ; Se o resultado for zero, JZ encerra a verificação: a porta está fechada.
 test dword [chaves],2
 jz .fim
 ; Aplique o mesmo teste de distância a cada personagem.
 mov eax,[homem]
 call perto_da_porta
 test eax,eax
 jz .fim
 mov eax,[mulher]
 call perto_da_porta
 test eax,eax
 jz .fim
 ; Todos os testes passaram. O painel verá o estado 2 (vitória).
 mov dword [estado],2
.fim:
 ret

; EAX = casa do personagem. A diferença para a porta deve ser 0, ±1 ou ±COLS.
perto_da_porta:
 ; Subtrair o índice da porta dá o deslocamento em casas na matriz.
 sub eax,[pos_porta]
 cmp eax,0
 je .perto
 cmp eax,1
 je .perto
 cmp eax,-1
 je .perto
 cmp eax,COLS
 je .perto
 cmp eax,-COLS
 je .perto
 xor eax,eax
 ret
.perto:
 mov eax,1
 ret
; No bônus o personagem recolhe a joia ao pisar nela. EAX é a casa
; e CL é o símbolo lido antes de gravar a posição.
recolher_diamante_bonus:
 cmp cl,'x'
 jb .fim
 cmp cl,'z'
 ja .fim
 ; Os símbolos x, y e z são joias. Troca por piso e soma uma ao contador.
 mov byte [mapa+eax],'.'
 inc dword [diamantes_bonus]
.fim:
 ret
