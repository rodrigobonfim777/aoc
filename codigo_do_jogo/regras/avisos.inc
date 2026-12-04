; Escolhe o aviso pelas regras do jogo; o C++ apenas apresenta o texto.
; EAX devolve o endereço da mensagem. O estado decide a mensagem principal;
; durante a partida há avisos específicos de resgate, coleta e fuga.
aviso_do_painel:
 ; Use o estado como índice da tabela. Cada endereço ocupa 4 bytes.
 ; O menu sai antes da leitura porque não tem entrada na tabela avisos.
 mov eax,[estado]
 cmp eax,MENU_FASES
 je .sem_aviso
 mov esi,[avisos+eax*4]
 ; A vitória na última fase troca a mensagem padrão pelo texto de jogo zerado.
 cmp eax,2
 jne .verificar_aviso_derrota
 cmp dword [fase],TOTAL_FASES-1
 jne .aviso
 mov esi,vitoria_bonus
 jmp .aviso
 ; Na derrota, o motivo escolhe um texto mais específico em outra tabela.
.verificar_aviso_derrota:
 cmp eax,3
 jne .aviso_preso
 mov eax,[motivo_derrota]
 mov esi,[avisos_derrota+eax*4]
 jmp .aviso
 ; A pausa conserva o texto da tabela. Durante o jogo, o resgate tem prioridade.
.aviso_preso:
 test eax,eax
 jnz .aviso
 cmp dword [presos],1
 jne .aviso_mulher
 mov esi,homem_preso
 jmp .aviso
.aviso_mulher:
 cmp dword [presos],2
 jne .objetivo
 mov esi,mulher_presa
 jmp .aviso
 ; Com a dupla livre, o bônus tem instrução própria.
.objetivo:
 cmp dword [fase],FASE_BONUS
 jne .objetivo_regular
 mov esi,ajuda_bonus
 jmp .aviso
 ; Depois da coleta regular, oriente a dupla a voltar para a porta azul.
.objetivo_regular:
 cmp dword [diamante_coletado],1
 jne .coleta
 mov esi,ajuda_fuga
 jmp .aviso
 ; Mostra primeiro o aviso de uma tentativa de coleta que falhou.
.coleta:
 cmp dword [aviso_coleta],0
 je .condicoes_coleta
 mov esi,[aviso_coleta]
 jmp .aviso
 ; Se a dupla já estiver posicionada, mostre a dica para apertar Espaço.
 ; Caso contrário, mantém a ajuda geral carregada no começo.
.condicoes_coleta:
 call dupla_ao_lado_diamante
 test eax,eax
 jz .aviso
 mov esi,ajuda_coleta
 ; A interface lê o ponteiro em EAX e o entrega ao painel do C++.
.aviso:
 mov eax,esi
 ret
.sem_aviso:
 xor eax,eax
 ret

section .rdata align=16
; Constantes de temporização e geometria do menu compartilhadas com o C++.
_jogo_intervalo dd INTERVALO_QUADRO
_jogo_quadros_passo dd QUADROS_PASSO
_jogo_quadros_guarda dd QUADROS_GUARDA
_jogo_menu dd BOTAO_X,BOTAO_Y,BOTAO_LARGURA,BOTAO_ALTURA,BOTAO_PASSO

; DD guarda endereços de 32 bits, em ordem de estado (0 a 3).
; DB guarda os bytes de cada texto. O 0 final marca o fim para o C++.
avisos dd ajuda,pausa,vitoria,derrota
ajuda db 'WASD/Setas: mover   Espaco: alavanca/resgate   P: pausa   R: reiniciar',0
ajuda_coleta db 'Aperte Espaco para pegar o diamante. Depois voltem a porta azul.',0
coleta_posicione_dupla db 'PARA PEGAR: um personagem de cada lado; depois aperte Espaco.',0
ajuda_fuga db 'DIAMANTE COLETADO! Levem os dois a porta azul e apertem Espaco.',0
homem_preso db 'PILANTRA PRESO! Aproxime a Patife e aperte Espaco para soltar.',0
mulher_presa db 'PATIFE PRESA! Aproxime o Pilantra e aperte Espaco para soltar.',0
pausa db 'Jogo pausado. Pressione P para continuar.',0
vitoria db 'Fase concluida! Pressione Enter para jogar a proxima fase.',0
vitoria_bonus db 'Jogo zerado! Pressione Enter para abrir o menu de fases.',0
ajuda_bonus db 'Passe sobre as joias. Um de cada lado da coroa + Espaco.',0
derrota db 'Game over! Pressione R para tentar novamente.',0
derrota_homem db 'O guarda capturou o Pilantra. Pressione R para reiniciar.',0
derrota_mulher db 'O guarda capturou a Patife. Pressione R para reiniciar.',0
derrota_algemas db 'A dupla ficou presa nas algemas. Pressione R para reiniciar.',0
derrota_porta db 'A Patife ficou presa nas algemas. Pressione R para reiniciar.',0
derrota_porta_pilantra db 'O Pilantra ficou preso nas algemas. Pressione R para reiniciar.',0

; Índices 0 a 5 correspondem aos valores de motivo_derrota.
avisos_derrota dd derrota,derrota_homem,derrota_mulher,derrota_algemas,derrota_porta,derrota_porta_pilantra
