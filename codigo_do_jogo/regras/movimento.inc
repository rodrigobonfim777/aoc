; EDX traz o deslocamento. Se a animação ainda está em curso, guarda
; apenas a última direção pedida para aplicar no próximo passo.
mover:
 cmp dword [quadros_restantes],0
 je iniciar_passo
 mov [proximo_rumo],edx     ; usa o toque mais recente na proxima casa
 ret

iniciar_passo:
 ; O destino muda pelas regras imediatamente. O desenho usa a origem
 ; registrada aqui para interpolar a posição durante a caminhada.
 mov eax,[homem]
 mov [origem_homem],eax
 mov eax,[mulher]
 mov [origem_mulher],eax
 call executar_passo
 mov eax,[origem_homem]
 cmp eax,[homem]
 jne .limpar_aviso
 mov eax,[origem_mulher]
 cmp eax,[mulher]
 je .fim
.limpar_aviso:
 mov dword [aviso_coleta],0
 mov eax,[origem_homem]
 mov ebx,[homem]
 mov edx,animacao_homem
 call atualizar_direcao
 mov eax,[origem_mulher]
 mov ebx,[mulher]
 mov edx,animacao_mulher
 call atualizar_direcao
 mov dword [quadros_restantes],QUADROS_PASSO-1 ; esta definindo quantos quadros faltam para a animacao terminar
.fim:
 ret
; entao quando houve movimento, o jogo ja atualizou a posicao

; EAX = origem, EBX = destino, EDX = dados de animacao do personagem.
; A fase de caminhada so avanca quando houve deslocamento.
atualizar_direcao:
 mov ecx,ebx
 sub ecx,eax ; ecx = ecx - eax -> deslocamento
 jz .fim
 cmp ecx,1 ; aqui testa o deslocamento
 je .direita
 cmp ecx,-1
 je .esquerda
 cmp ecx,-COLS
 je .costas
 mov ecx,3
 jmp .gravar
.direita:
 xor ecx,ecx  ; 0 é o cod da animacao para a direita
 jmp .gravar
.esquerda:
 mov ecx,1 ; 1 cod para esquerda
 jmp .gravar
.costas:
 mov ecx,2 ;2 cod para as costas
.gravar:
 mov [edx],ecx  ;salva a direcao na animacao do personagem em [edx]
 mov ecx,[edx+4] ; guarda o numero do quadro atual
 add ecx,2 ; avança 2 quadros
 and ecx,QUADROS_PERSONAGEM-1 ; quando a soma chegar a 4, volta ao quadro 0
 mov [edx+4],ecx ;salva o novo quadro
.fim:
 ret

; até aqui, ja sei onde esta o personagem
; a direcao dele
; e qual o quadro ira iniciar o passo



; EAX retorna 1 quando um tick muda a imagem. A pausa congela a transicao.
avancar_animacao:
 push ebx ; coloca na pilha o ebx
 xor ebx,ebx ; zera o ebx
 cmp dword [estado],1  ; compara se o jogo estiver pausado
 je .fim     
 cmp dword [estado],0  ;jogo esta rolando
 jne .movimento ; se for outro estado, pula as animacoes de prisao
 test dword [presos],1 ;o bit mais a direita de preso é do Pilantra, 0 ele esta livre
 jz .animar_patife
 ;animacao_home+8 -> contador da animacao de prisao
 inc dword [animacao_homem+8] ;soma 1 no contador de animacao de prisao
 test dword [animacao_homem+8],3 ;verifica se é multiplo de 4 ?
 jnz .animar_patife
 mov ebx,1 ; alerta de mudança visual
.animar_patife:
 test dword [presos],2   ;patife é o 2 bit a direita
 jz .movimento
 inc dword [animacao_mulher+8] 
 test dword [animacao_mulher+8],3
 jnz .movimento
 mov ebx,1
.movimento:
 cmp dword [quadros_restantes],0 ;compara os quadros restantes
 je .comando
 dec dword [quadros_restantes] ; decrementa os quadros
 mov ebx,1  ;marca a atualizacao
 jnz .fim
.comando:
 cmp dword [estado],0
 jne .fim
 xor edx,edx
 ; Consome o rumo pendente. Se estiver vazio, usa a tecla ainda mantida.
 xchg edx,[proximo_rumo]  ; troca o valor de edx para [proximo_rumo] e vise-versa
 test edx,edx ; testa se tem uma direcao
 jnz .iniciar
 cmp dword [tecla_movimento],0 ;verfica se tem uma tecla pressionada
 je .fim
 mov edx,[rumo_ativo] ; se tiver tecla pressionada, carrega um rumo ativo
.iniciar: ; as duas direcoes em edx
 call iniciar_passo
 mov ebx,1 ;sinaliza a atualizacao
.fim:
 mov eax,ebx ;copia a sinalizacao de atualizacao para eax
 pop ebx ; restaura ebx 
 ret ; retorna deixando o resultado em eax

; EAX = deslocamento de uma casa. Devolve o indice da direcao em ECX.
direcao_do_deslocamento:
; a ideia e transformar um deslocamento em indice
 xor ecx,ecx
 cmp eax,1 ; se for direita
 je .fim ; segue com indice 0
 inc ecx  ;avança para o indice 1
 cmp eax,-1  
 je .fim
 inc ecx  ; indice 2
 cmp eax,-COLS  
 je .fim
 inc ecx
.fim:
 ret

; Aplica a dupla de movimentos com a mesma rotina de colisão.
; Ex.: D soma 1 ao Pilantra e subtrai 1 da Patife. W subtrai COLS dos dois.
executar_passo:
 mov esi,homem   ;esi = posicao do Pilantra
 call tentar_passo
 cmp dword [estado],0   
 jne .fim
 cmp edx,1  ; edx compara seu valor vindo da interface com 1, o da direita
 je .espelhar
 cmp edx,-1
 jne .direita
.espelhar:
 neg edx                    ; so o deslocamento horizontal muda de sinal
.direita:  
 mov esi,mulher ; apenas tenta executar o passo da patife
 call tentar_passo

.fim:
 ret

; ESI aponta para a posição a atualizar; EDX é o deslocamento.
; EBX identifica o personagem na máscara presos: 1 = Pilantra, 2 = Patife.
tentar_passo:
 mov ebx,1
 cmp esi,homem
 je .verificar_preso
 mov ebx,2
.verificar_preso:
 test [presos],ebx ; se der 0 ele ta livre
 jnz .fim   
 call virar_personagem      ; vira antes de testar a parede ou outro obstaculo
 mov eax,[esi]
 add eax,edx   ; calcula o deslocamento
 ; O parceiro ocupa a casa mesmo quando esta preso. O resgate usa Espaco.
 cmp esi,homem
 jne .verificar_homem
 cmp eax,[mulher]    ; eax esta com o destino do pilantra
 je .fim
 jmp .verificar_terreno
.verificar_homem:
 cmp eax,[homem]   ; se caso o pilantra ja estiver na casa que ele quer ir
 je .fim
.verificar_terreno:
 mov cl,[mapa+eax]    ; le a casa candidata, guarda o simbolo
 bloquear_casa_solida cl,.fim    ; se for um obstaculo    
 cmp cl,'E'    ; E é o simbolo da entrada
 jne .grade
 ; B (bit 1) abre a porta E; A (bit 0) abre a grade G.
 test dword [chaves],2 ; aqui verifica se o jogador tem a chave
 jz .fim
 jmp .entrar
.grade:
 cmp cl,'G'
 jne .entrar
 test dword [chaves],1
 jz .fim
.entrar:
 ; Grava a casa somente após checar parceiro, terreno, porta e grade.
 mov [esi],eax   ; coloca a posicao desejada em eax
 cmp dword [fase],FASE_BONUS   ;verifica se é a fase bonus
 je recolher_diamante_bonus    
 cmp eax,[pos_guarda]
 je .guarda
 cmp eax,[pos_guarda_extra]
 je .guarda
 cmp cl,'T'   ; ve se tem armadilha
 jne .fim
 ; OR liga o bit do personagem sem alterar o bit do parceiro.
 or [presos],ebx   ; marca o persgonaem atual como preso
 cmp esi,homem  ;ve qual é o personagem que acabou de ser preso
 jne .prender_patife
 mov dword [animacao_homem+8],0   ; zera o contador da animacao
 jmp .verificar_derrota
.prender_patife:
 mov dword [animacao_mulher+8],0 
.verificar_derrota:  ; serve se os 2 personagens estao presos
 ; Com B desligada, o parceiro do outro lado não alcança a alavanca.
 test dword [chaves],2   ;verifica se a chave B esta ativada
 jnz .verificar_dupla_presa
 cmp dword [fase],FASE_PRAIA ; ve se é fase Praia
 je .verificar_captura_praia
 ;fora da fase praia e sem a chave b ligada
 test dword [presos],2   ; verifica se a patife esta presa
 jz .verificar_dupla_presa ; ai se tiver testa a dupla
 mov eax,4   ;o 4 indica que nao tem possibilidade de resgate
 jmp encerrar_derrota
 ; agora na praia e com b desligado
.verificar_captura_praia:
 test dword [presos],1 ; analiso o pilantra, 0 ele ta livre
 jz .verificar_dupla_presa
 mov eax,5   ;o 5 é que o pilantra esta preso e sem possibilidade  de resgate
 jmp encerrar_derrota
.verificar_dupla_presa:
 cmp dword [presos],3  ;se os 2 estiverem presos
 jne .fim
 mov eax,3  ; 3 perdeu
 jmp encerrar_derrota
.guarda:
 mov eax,1 ; guarda pegou o pilantra
 cmp esi,homem  ;
 je .derrota
 mov eax,2
.derrota:
 jmp encerrar_derrota
.fim:
 ret

; ESI = personagem, EDX = comando (ja espelhado para a Patife).
; Conserva o comando e a mascara de prisao usados por tentar_passo.
virar_personagem:
 push eax
 push ecx
 mov ecx,animacao_homem  ;seleciona o bloco de animacao do pilantra
 cmp esi,homem  ; verifica o personagem
 je .direcao  ;escolhe o pilantra
 mov ecx,animacao_mulher
.direcao:
 xor eax,eax
 cmp edx,1
 je .gravar
 mov eax,1 ;prepara o codigo para a animcao da esquerda
 cmp edx,-1 
 je .gravar
 mov eax,2 
 cmp edx,-COLS
 je .gravar
 mov eax,3
.gravar:
 mov [ecx],eax ;coloca o cod da animacao nos dados de animacao 
 pop ecx  ; ecx e a eax voltam ao seus valores, mas é atualizado o conteudo, e nao o endereço
 pop eax
 ret
