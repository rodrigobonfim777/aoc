; Estado reserva na memória o que o jogo precisa saber sobre a fase carregada

; BLOCO 1: FASE E MAPA
; Dados mutáveis da partida. As regras consultam e alteram estes valores.
; Configuração da fase ativa, copiada da tabela em mapas.inc no reinício.
; Prepara a partida, carregando as posicoes iniciais, usado em fase.inc

global _jogo_tentativa, _jogo_estado
_jogo_tentativa dd 0
fase dd 0                                ; 0 cadeia, 1 museu, 2 praia, 3 bônus
tamanho_mapa dd 0                        ; guarda quantas casas o mapa tem que são 19 colunas e 15 linhas
pos_porta dd 0                           ; guarda a posição da porta
chaves_necessarias dd 0                  ;
; A matriz usa um byte por casa: o índice i lê diretamente [mapa+i].
; Posições e contadores usam dd: cada valor inicializado ocupa 4 bytes.
mapa times COLS*ROWS db 0                ; cópia editável da fase

; BLOCO 2: SITUAÇÃO DA PARTIDA

homem dd LEFT_START                      ; pra saber a casa do Pilantra, começando na posição escolhida
mulher dd RIGHT_START                    ; para saber a casa da Patife, cada fase define a posição
chaves dd 0                              ; bit 0 = A de valor 1, bit 1 = B de valor 2, bit 0 e 1 ligadas, o valor é 3
presos dd 0                              ; bit 0 = homem algemado, bit 1 = mulher algemada, valor 0 são os dois livres
diamante_coletado dd 0                   ; 0 significa que ainda não foi coletado e 1 que foi coletada
diamantes_bonus dd 0                     ; quantas joias foram recolhidas
; Ponteiro para um aviso temporário, ou zero quando não há aviso.
aviso_coleta dd 0
_jogo_estado:
estado dd 0                              ; 0 jogando, 1 pausa, 2 vitória, 3 derrota, 4 menu
motivo_derrota dd 0                      ; 1/2 guarda pegou homem/mulher; 3 dupla presa; 4/5 Patife/Pilantra sem resgate


; BLOCO 3: GUARDAS
; A rotina de patrulha recebe em EBP o endereco de um destes blocos.
; destino é planejado antes da animação. pos guarda a última casa confirmada
; e é o valor usado para decidir se houve captura.
; struc define os deslocamentos dos campos, sem alocar outro guarda.
; São cinco dwords: pos +0, destino +4, quadros +8, origem +12, direção +16.

struc guarda                             ; struc define a ordem e tamanho dos campos, cada um tem 4 bytes e resd avança 4 bytes
 .pos resd 1                             ; ultima casa do guarda
 .destino resd 1                         ; casa que ele irá ocupar
 .quadros resd 1                         ; quantas atualizoes pra terminar o passo
 .origem resd 1                          ; casa de onde ele saiu
 .direcao resd 1                         ; direção do sprite, lado que está virado
endstruc

pos_guarda             dd GUARDA_INICIO  ; constante em config.inc pra posição inicial guarda
destino_guarda         dd GUARDA_INICIO
quadros_guarda         dd 0              ; dd 0 porque ainda não tem movimento
origem_guarda          dd GUARDA_INICIO
direcao_guarda         dd 3              ; direita/esquerda/costas/frente, dd = 3 para começar com o guarda de frente

; Segundo bloco com o mesmo layout. Posição -1 indica guarda ausente.
pos_guarda_extra       dd -1             ; essa parte seria para a ideia de fazer uma fase com dois guardas, implementação futura
destino_guarda_extra   dd -1             ;
quadros_guarda_extra   dd 0
origem_guarda_extra    dd -1
direcao_guarda_extra   dd 3


; BLOCO 4: MOVIMENTO DA DUPLA
; Dados de animação da dupla. Origem e posição atual permitem desenhar
; o deslocamento entre casas; quadros_restantes mede o tempo do passo.

origem_homem dd LEFT_START               ; guarda a casa de onde saiu
origem_mulher dd RIGHT_START
quadros_restantes dd 0                   ; quanto falta pra terminar o passo
animacao_homem dd 0,0,0                  ; direcao, fase da caminhada, tempo na algema
animacao_mulher dd 1,0,0
; Tecla mantida, sua direção e o último comando pendente, respectivamente.
tecla_movimento dd 0                     ; guarda a tecla de movimento mantida
rumo_ativo dd 0                          ; guarda o deslocamento
proximo_rumo dd 0                        ; guarda a ultima direção pedida, enquanto terminava o passo
direcoes dd -COLS,-1,1,COLS              ; vizinhos: cima, esquerda, direita, baixo


; BLOCO 5: MEMÓRIA DA BUSCA
; Fila e predecessores da busca em largura. Espaço para uma entrada por casa.
; resd reserva dwords em .bss: 19*15 = 285 entradas e 1.140 bytes por vetor.
; fila[k] é a k-ésima casa enfileirada; anterior[i] é quem levou à casa i.
; Ambos usam índice*4 no endereço, ao contrário do mapa, que usa índice*1.

section .bss align=16
fila resd COLS*ROWS
anterior resd COLS*ROWS
