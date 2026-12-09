#
# The listing shows
#
# 00527 102440 MODE0:  SUB     0,0
# 00530 040204         STA     0,I2FLG
# 00531 040205         STA     0,I3FLG
# 00532 040137         STA     0,MRFLG
#  ...
# 00536 102520         SUBZL   0,0
# 00537 040203         STA     0,I1FLG
#
# The final tape shows
#
# 00536 102520         SUBZL   0,0
# 00537 101000         MOV     0,0
# 00540 040204         STA     0,I2FLG
#
# The listing shows
#
#  "MODE 0: INST 1 ONLY"
#    I1FLG <= 1
#    I2FLG <= 0
#    I3FLG <= 0
#    MRFLG <= 0
#
#  "MODE 1: INSTS 1 + 2, MODIFY RESONATOR FLAG SET"
#    I1FLG <= 1
#    I2FLG <= 1
#    I3FLG <= 0
#    MRFLG <= 1
# (The annotation shows the MRFLG <= 0 as replaced with MOV 0,0. However
#  it is not explicitly set to zero which seems like an oversight)
#
#  "MODE 2: INST 1, 2, 3"
#    I1FLG <= 1
#    I2FLG <= 1
#    I3FLG <= 1
#    MRFLG <= 0
#
#  "MODE 3: INSTS 1 + 3 + MODIFY RESONATORS"
#    I1FLG <= 1
#    I2FLG <= 0
#    I3FLG <= 1
#    MRFLG <= 1
# (The annotation shows the MRFLG <= 0 as replaced with MOV 0,0. However
#  it is not explicitly set to zero which seems like an oversight)
#
# (It turns out that MRFLG is never set in final.)
#
# So a patch to final which is not shown on the annotated listing
# results in mode 0 playing instrument 2, and not setting instrument 1,
# leaving it in the previous mode state.

# Restore the documented behavior, change
# 0450 STA 0,I2FLAG
#  to
# 0450 STA 0,I1FLG

d 00450 040203



# Lamp X, Y coordinates are stored as two 8 bit bytes in a 16 bit word.
# The high byte is 0..15, occupying 4 bits. The low byte is 0 to 63, 
# occupying 6 bits. After doing coordinate transforms to the coordinates
# (by adding signed offsets to each byte), the coordinates are clamped
# by ANDing with a mask.
#
# In the listing, the mask is specified 7477 (0001111 00111111). This
# clamps the high byte to modulus 16 and the low byte to modules 64,
# matching the dimensions of the lamp array.
#
# On the tape, the mask is 6074 (001100 00111100); this makes no sense.
#
# To restore the listing behavior:

d 06074 007477

# In the listing (pg 28), several patches to RMOD are written.
#
# Listing
#  01061 024074  LDA    1,RANDP ;RANDP ON PG 0 @ 253
# with the following hand written patch
#  01061 024253  LDA    1,JRAND ;JRAND ON PG 0 @ 253
#
# The tape has
#  01061 024153  LDA    1,PMSK1
#
# I believe that this was a error in entering the patch value on the switch
# file. To enter the correct patch:

d 01061 024253

# Also:
#
# Listing
#  01067 026074  LDA   1,@RANDP
# with the following hand written patch
#  01067 026253  LDA   1,@JRAND
#
# The tape has
#  01067 046253  STA   1,@JRAND
#
# I believe that this was a error in entering the patch value on the switch
# file. To enter the correct patch:

d 01067 026253



# On page 31, the listing shows
#  03374 040236  STA   0,E2BSE
# The tape has
#  03374 063077  DOC   0,77
#
# This makes no sense; either a patch mis-keyed, or a erroneous memory write
# bug. To restore the listed code:

d 03374 040236




