# Mode 7 com o fundo repetido: o desenho em ARM tratava o deslocamento, de 10 bits com sinal à parte,
# como um número de 9 bits, e a imagem saía até 512 pontos fora do lugar (tela "Mode 7" da 240p Test
# Suite). Aqui ele volta à conta do desenho em C do mesmo núcleo.
s/yy += ((VOffset - CentreY) << (32 - 10 + 1)) >> (32 - 10 + 1) *;/yy += (VOffset - CentreY) % 1023;/
s/xx = ((HOffset - CentreX) << (32 - 10 + 1)) >> (32 - 10 + 1);/xx = (HOffset - CentreX) % 1023;/
