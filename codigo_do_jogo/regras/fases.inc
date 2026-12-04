; Enter só avança depois da vitória. No bônus, abre o menu de fases.
proxima_fase:
 cmp dword [estado],2
 jne .fim
 cmp dword [fase],TOTAL_FASES-1
 je .menu
 ; Os índices começam em zero. Avance e carregue o mapa da nova fase.
 inc dword [fase]
 jmp reiniciar
.menu:
 mov dword [estado],MENU_FASES
.fim:
 ret

; No menu, as teclas 1 a 4 correspondem aos índices de fase 0 a 3.
; Subtrai '1' da tecla, valida o índice e carrega a fase escolhida.
escolher_fase:
 sub eax,'1'
 cmp eax,TOTAL_FASES
 jae .fim
 mov [fase],eax
 jmp reiniciar
.fim:
 ret

; Copia o mapa original da fase para desfazer mudanças como algemas removidas.
reiniciar:
 ; Marca a nova tentativa e salva os registradores usados na cópia.
 inc dword [_jogo_tentativa]
 push esi
 push edi
 push ecx
 ; Cada entrada de fases tem 7 dwords (28 bytes). EAX aponta para
 ; o registro com mapa, posições iniciais, tamanho, porta e máscara de chaves.
 mov eax,[fase]
 imul eax,7*4
 add eax,fases
 ; REP MOVSB copia ECX bytes da origem ESI para o destino EDI.
 mov esi,[eax]
 mov edi,mapa
 mov ecx,[eax+16]
 mov [tamanho_mapa],ecx
 rep movsb
 pop ecx
 pop edi
 pop esi
 ; O campo no deslocamento 20 traz o índice da porta (-1 no bônus).
 mov edx,[eax+20]
 mov [pos_porta],edx
 mov edx,[eax+24]
 mov [chaves_necessarias],edx
 ; Origem e destino começam juntos para não animar a entrada na fase.
 ; O guarda começa parado, voltado para frente. No bônus, sua posição é -1.
 mov edx,[eax+12]
 mov [pos_guarda],edx
 mov [origem_guarda],edx
 mov [destino_guarda],edx
 mov dword [quadros_guarda],0
 mov dword [direcao_guarda],3
 mov edx,-1
 ; Nesta versão as fases têm no máximo um guarda; o bônus não tem nenhum.
 mov [pos_guarda_extra],edx
 mov [origem_guarda_extra],edx
 mov [destino_guarda_extra],edx
 mov dword [quadros_guarda_extra],0
 mov dword [direcao_guarda_extra],3
 ; Restaurar as posições da dupla também redefine a origem de cada animação.
 mov edx,[eax+4]
 mov [homem],edx
 mov [origem_homem],edx
 mov edx,[eax+8]
 mov [mulher],edx
 mov [origem_mulher],edx
 ; Limpa progresso, animações e teclas pendentes da tentativa anterior.
 mov dword [chaves],0
 mov dword [presos],0
 mov dword [diamante_coletado],0
 mov dword [diamantes_bonus],0
 mov dword [aviso_coleta],0
 mov dword [estado],0
 mov dword [motivo_derrota],0
 ; Cancela a animação anterior e zera quadro de caminhada e tempo de algema.
 ; As direções iniciais são 0 (direita) para Pilantra e 1 (esquerda) para Patife.
 mov dword [quadros_restantes],0
 mov dword [animacao_homem],0
 mov dword [animacao_homem+4],0
 mov dword [animacao_homem+8],0
 mov dword [animacao_mulher],1
 mov dword [animacao_mulher+4],0
 mov dword [animacao_mulher+8],0
 ; Descarta o movimento segurado, o rumo atual e o rumo enfileirado.
 mov dword [tecla_movimento],0
 mov dword [rumo_ativo],0
 mov dword [proximo_rumo],0
 ret

; Registra a primeira causa; a caixa e desenhada dentro do jogo.
; EAX traz o motivo. Só registra a derrota durante a partida (estado 0).
encerrar_derrota:
 cmp dword [estado],0
 jne .fim
 mov [motivo_derrota],eax
 mov dword [estado],3
.fim:
 ret
