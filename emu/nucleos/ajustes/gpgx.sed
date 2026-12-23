# Som mais leve para o Old 3DS. O DSP do console toca a 32.728 Hz: gerar a 44.100 é desperdício.
s/^#define SOUND_FREQUENCY 44100/#define SOUND_FREQUENCY 32000/
# A conversão de taxa do FM e do PSG passa do filtro longo (sinc) para a interpolação linear.
s/config.hq_fm  *= 1;/config.hq_fm = 0;/
s/config.hq_psg  *= 1;/config.hq_psg = 0;/
