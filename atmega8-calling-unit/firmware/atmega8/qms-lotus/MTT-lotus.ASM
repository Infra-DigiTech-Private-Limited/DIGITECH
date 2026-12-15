
; lotus calling unit




.INCLUDE  "m8def.inc"
.cseg
.org	00
	rjmp	test
.org	8
;	rjmp	isr
.org	030

test:
;	ldi	r27,3
;	ldi	r28,4
;	ldi	r29,6

;	mov	r2,r27
;	ldi	r16,100
;	mul	r2,r16
	
;	mov	r2,r0
;	mov	r3,r28
;	ldi	r16,10
;	mul	r3,r16
;	add	r2,r0
;
;	add	r2,r29

;	ldi	r26,$64
;	ldi	r27,$00
;	ldi	r16,5
;	st	x+,r16
	
	
;	ldi	r26,$64
;	ldi	r27,$00
;	ld	r16,x+
	

	ldi	r24,01
	cli
	ldi	R16,01
	out 	sph,r16
	ldi 	r16,$e8
	out 	spl,r16		
	;ldi	spl,$e8
	ldi	r27,4
	ldi	r28,5
	ldi	r29,6
	ldi	r26,7

	ldi	r16,0
	sts	203,r16
	sts	204,r16
	sts	205,r16
	sts	206,r16

	cli
	in  	r16,sfior
	andi	r16,$0
	out	sfior,r16
	ldi	r16,255
	out	ddrb,r16
	
	
	ldi	r16,$f
	out	ddrc,r16
	ldi	r16,$e3
	out	ddrd,r16
	ldi	r16,$0
	out	portb,r16
	ldi	r16,$f
	out	portc,r16
	sbi	portc,6
	ldi	r16,$ff
	out	portd,r16
	cbi	portd,5
	cbi	portd,6

	in  	r16,sfior
	andi	r16,$0fb
	out	sfior,r16
	
	;cbi	sfior,2
;ldi	r16,$f8
;out	pinc,r16
;	out	portc,r16

	ldi	r16,250
	sts	132,r16
	ldi	r16,$40
;	out	admux,r16
	ldi	r16,$e1
;	out	adcsra,r16
	ldi	r23,0
	ldi	r16,0
	sts	159,r23   	
	
	;ldi	r23,1
;eee1:	sbic	portd,1
;	rjmp	eee1
	
	;mov	r5,r6

	ldi	r16,00
	out	tccr1a,r16
	ldi	r16,01
	out	tccr1b,r16
	ldi	r16,04
	out	timsk,r16
	ldi	r16,$ff
	out	tcnt1h,r16
	ldi	r16,00
	out	tcnt1l,r16
	
	

	 ldi	r16,25
	 ldi	r17,0
	 
	 out	ubrrh,r17
	 out	ubrrl,r16
	 ldi	r16,(1<<rxen)|(1<<txen)
	 out	ucsrb,r16
	 ldi	r16,(1<<ursel)|(3<<ucsz0)
	 out	ucsrc,r16
	 	
	
	
	
	ldi	r16,15
	mov	r4,r16
	ldi	r16,40
	mov	r5,r16
;	ldi	r16,65
;	mov	r7,r16
;	mov	r2,r7
	ldi	r16,0
	mov	r8,r16

;	rcall	wreep

	ldi	r16,7
	out	portb,r16
	ldi	r16,$80
	out	portd,r16
	rcall	rdeep

	ldi	r16,$0
	out	portd,r16

	cli
	ldi	r16,0
	sts	234,r16
	
;	cbi	portc,1	
	

;str:	ldi	r16,$ff
;	out	portb,r16
;	rcall	dly1m
;	ldi	r16,00
;	out	portb,r16
;	rcall	dly1m
;	rjmp	str

	cli
	nop
llk:
;	rcall	start

;	ldi	r16,$4e
;	rcall	sndi2c
;	ldi	r16,$55
;	rcall	sndi2c
;	rcall	stop
;	
;	ldi	r24,'D'
;	rcall	sndta
;llo:	rjmp	llo
	



	rcall	lcdint
	rcall	lcdint
	rcall	lcdint
	;rcall	lcdint2
	ldi	r16,0
	sts	152,r16







	













	rcall	dmsg1
	rcall	dmsg2
	
	rcall	dly1m
	rcall	clear	
	rcall	dmsg3
	rcall	dmsg4
	
	rcall	clr92
	ldi	r17,0
	sts	291,r17
	ldi	r17,0
	sts	297,r17


	
stt:
		
jjj:	rcall	rdkb
	lds	r17,100
	cpi	r17,$ff
	brne	jjj12

	rjmp	jjj2

jjj12:	cpi	r17,'*'
	brne	cha
	rjmp	sndstr

cha:	cpi	r17,'#'
	brne	rdnu
	rjmp	sndash

rdnu:	lds	r17,292
	cpi	r17,' '
	breq    b92
	rcall	clr92


b92:	lds	r17,293
	sts	292,r17
	
	
	lds	r17,294
	sts	293,r17
		
	
	lds	r17,295
	sts	294,r17
		
	
	lds	r17,100
	sts	295,r17
	
	ldi	r17,1
	sts	291,r17
	
	lds	r17,297
	cpi	r17,4
	brne	aa8
	rcall	clr92
	lds	r17,100
	sts	295,r17
	ldi	r17,0
	sts	297,r17
aa8:	rcall	dis92
	lds	r17,297
	inc	r17
	sts	297,r17

	rjmp	jjj
	
				
sndstr:	
	lds	r17,301
	cpi	r17,'0'
	brne	jjj33
	lds	r17,302
	cpi	r17,'0'
	brne	jjj33
	lds	r17,303
	cpi	r17,'0'
	brne	jjj33
	rcall	clear
	rcall	disend
	rcall	dly1m
	rcall	clear	
	rcall	dmsg3
	rcall	dmsg4
	ldi	r17,'C'
	ldi	r16,$4f
	rcall	lout1
	
	rcall	jjj3
	rjmp	jjj
	

jjj33:	rcall	strsnd

sec4dly:
	ldi	r16,$5
	ldi	r17,$ff
	ldi	r18,$ff
;	ldi	r19,$ff
;-----------------------------------------------------------------


repeat:	cli	
	sbis	ucsra,rxc

rrr34:	rjmp	jjjj4
rrr45:	in	r25,udr
	cpi	r25,'('
	brne	rrr34
	push	r16
	push	r17
	push	r18
	rcall	rcvdis
	pop	r18
	pop	r17
	pop	r16

jjjj4:	;dec	r19
	;cpi	r19,0
	;brne	repeat
	dec	r18
	cpi	r18,0
	brne	repeat
	dec	r17
	cpi	r17,0
	brne	repeat
	dec	r16
	cpi	r16,0
	brne	repeat
	rjmp	jjj
	














	
			
sndash:	lds	r17,291
	cpi	r17,1
	breq	sndn
	
	ldi	r24,'('
	rcall	sndta
	ldi	r24,'#'
	rcall	sndta
	

	ldi	r24,'#'
	rcall	sndta
	
	ldi	r24,'#'
	rcall	sndta
	
	ldi	r24,'#'
	rcall	sndta
	

	ldi	r24,')'
	rcall	sndta
	rjmp	sec4dly
	
	
sndn:	lds	r17,292
	cpi	r17,'0'
	brne	vv1
	lds	r17,293
	cpi	r17,'0'
	brne	vv1
	lds	r17,294
	cpi	r17,'0'
	brne	vv1
	lds	r17,295
	cpi	r17,'0'
	brne	vv1
	rjmp	vvv3
		
vv1:	lds	r17,292
	cpi	r17,' '
	breq	vv2
	rjmp	vvv3
vv2:
	lds	r17,293
	cpi	r17,'0'
	brne	vv3
	lds	r17,294
	cpi	r17,'0'
	brne	vv3
	lds	r17,295
	cpi	r17,'0'
	brne	vv3
	rjmp	vvv2
	



vv3:	lds	r17,293
	cpi	r17,' '
	breq	vv4
	rjmp	vvv3
vv4:	lds	r17,294
	cpi	r17,'0'
	brne	vv5
	lds	r17,295
	cpi	r17,'0'
	brne	vv5
	rjmp	vvv2
		
vv5:	lds	r17,294
	cpi	r17,' '
	breq	vv6
	rjmp	vvv3
vv6:	lds	r17,295
	cpi	r17,'0'
	brne	vv7
	rjmp	vvv2
	



		
vv7:	lds	r17,295
	cpi	r17,' '
	breq	vv8
	rjmp	vvv3
vv8:	rjmp	vvv2
	
	


vvv3:

	ldi	r24,'('
	rcall	sndta
	lds	r24,292
	rcall	sndta
	lds	r24,293
	rcall	sndta
	lds	r24,294
	rcall	sndta
	lds	r24,295
	rcall	sndta
	ldi	r24,')'
	rcall	sndta
vvv2:	
bb:	ldi	r17,0
	sts	291,r17
	rcall	clr92
	rjmp	sec4dly
	
		


jjj2:	cli	
	sbis	ucsra,rxc

rrr3:	rjmp	jjj
	in	r25,udr
	cpi	r25,'('
	brne	rrr3
	rcall	rcvdis
	rjmp	jjj
	
	
	
rcvdis:	rcall	rcvdta
	sts	200,r25
	rcall	rcvdta
	sts	201,r25
	
	rcall	rcvdta
	sts	202,r25
	rcall	rcvdta
	sts	203,r25
	
	rcall	rcvdta
	sts	204,r25
	rcall	rcvdta
	sts	205,r25
	
	rcall	rcvdta
	sts	206,r25
	rcall	rcvdta
	sts	207,r25
	rcall	rcvdta
	sts	208,r25
	rcall	rcvdta
	sts	209,r25
	
	rcall	rcvdta
	sts	210,r25
	rcall	rcvdta
	sts	211,r25
	lds	r25,200
	cpi	r25,'P'
	breq	jjj3
	mov	r17,r25
	ldi	r16,$4f
	rcall	lout1
	ret
	
jjj3:
	ldi	r17,' '
	ldi	r16,$44
	rcall	lout1
	
	ldi	r17,' '
	ldi	r16,$45
	rcall	lout1
	
	ldi	r17,' '
	ldi	r16,$46
	rcall	lout1
	ldi	r16,$44
	lds	r17,201
	cpi	r17,'0'
	brne	jjj55
	lds	r17,202
	cpi	r17,'0'
	brne	jjj55
	
	lds	r17,201
	sts	301,r17
	lds	r17,202
	sts	302,r17
	lds	r17,203
	sts	303,r17
	
	lds	r17,203
	ldi	r16,$44
	rcall	lout1
	
	rjmp	jjj66


jjj55:	ldi	r16,$44
	lds	r17,201
	cpi	r17,'0'
	brne	aa1
	lds	r17,202
	cpi	r17,'0'
	brne	aa2
	brne	aa3
	







aa1:	lds	r17,201
	sts	301,r17
	rcall	lout1
	inc	r16
	
aa2:	lds	r17,202
	sts	302,r17
	rcall	lout1
	inc	r16	
	
aa3:	lds	r17,203
	sts	303,r17
	rcall	lout1
		
		
jjj66:	lds	r17,204
	ldi	r16,6
	rcall	lout1
	
	
	lds	r17,205
	ldi	r16,7
	rcall	lout1
		
	
	lds	r17,206
	ldi	r16,8
	rcall	lout1
				
		
		
	lds	r17,207
	ldi	r16,9
	rcall	lout1
	
	
	lds	r17,208
	ldi	r16,10
	rcall	lout1
		
	
	lds	r17,209
	ldi	r16,11
	rcall	lout1
	
	
	
	ldi	r17,' '
	ldi	r16,15
	rcall	lout1
	ret
	
		
		
		
		
disend:		
	rcall	dmsg5
	ret
	
	
	
strsnd:	ldi	r24,'('
	rcall	sndta
	ldi	r24,'*'
	rcall	sndta
	

	ldi	r24,'*'
	rcall	sndta
	
	ldi	r24,'*'
	rcall	sndta
	
	ldi	r24,'*'
	rcall	sndta
	

	ldi	r24,')'
	rcall	sndta
ccvv:	rcall	clr92
	rcall	dis92
	rcall	nokey	
	ret	
		
		
clr92:	ldi	r17,' '
	sts	292,r17
	sts	293,r17
	sts	294,r17
	sts	295,r17
	sts	297,r17
	ret		
	
	
dis92:	lds	r17,292
	ldi	r16,$48
	rcall	lout1
	
	
	
	lds	r17,293
	ldi	r16,$49
	rcall	lout1
		
	
	
	lds	r17,294
	ldi	r16,$4a
	rcall	lout1
		
	
	lds	r17,295
	ldi	r16,$4b
	rcall	lout1
		
	ret

rcvdta:		sbis	ucsra,rxc
		rjmp	rcvdta
		in	r25,udr
		ret	



	
sndta:
txx5:	 
	 sbis	ucsra,udre
	 rjmp	txx5
	 ;ldi	r16,$41

	  out	udr,r24
	  
	  rcall	dly
	  rcall	dly
	  rcall	dly
	  rcall	dly
	  
          ret
	 
	 






	rcall	dmsg1
xzx:

	rjmp	pmde
uuy:	rcall	dly5m
	cpi	r16,0
	brne	cmde
ttt1:	rjmp	rd2

;'eee:	rjmp	ttt1

cmde:	cpi	r16,1
	breq	pmde
	rjmp	rd2
	
pmde:	cli

	ldi	r16,$44	;display pos
	mov	r13,r16
	rcall	clear
	ldi	r16,0
	sts	400,r16    ;voltage steps

	ldi	r16,1
	sts	106,r16
	rcall	dismsg
	rcall	disv	
	mov	r10,r7
	ldi	r16,50
	mov	r11,r16
	;sei
	rcall	dly1

pmde1:	cli
	rcall	disv
	;sei
	sbis	pinc,3
	rjmp	incr10

	sbis	pind,0
	rjmp	inc106
	
	sbis	pinc,4
	rjmp	rmode2

	sbis	pinc,5
	rjmp	decr10
		
	rjmp	pmde1

rmode2:	rcall	wreep
rd2:	
	rcall	clear
	
	lds	r16,100
	ldi	r17,10
	mul	r16,r17
	mov	r18,r1
	mov	r16,r0
	sts	127,r18
	sts	128,r16
	
	ldi	r16,00
	sts	142,r16
	sts	153,r16
	sts	154,r16
	sts	155,r16
;---------------------------
;old	
;	ldi	r16,60
;	sts	143,r16
;	
;	ldi	r16,3
;	sts	141,r16
;	ldi	r16,0
;	sts	140,r16
;	sts	151,r16
;-----------------------------				
	ldi	r17,10
	sts	209,r17
	ldi	r17,0
	sts	210,r17



	lds	r16,209
	sts	141,r16		; pipe delay 
	lds	r16,210
	sts	143,r16



	lds	r16,102
	ldi	r17,5
	mul	r16,r17
	mov	r18,r1
	mov	r16,r0
	sts	129,r18
	sts	130,r16
		
	rcall	d100
	rcall	doft
	rcall	disd
	rcall	disol
	ldi	r16,5
	mov	r13,r16
	rcall	dsph

	ldi	r16,$45
	mov	r13,r16
	rcall	dspl
	
iiu:	;rcall	readv
	;rcall	rdadc
	;rcall	rpwr
	rcall	moton
	ldi	r16,1
	sts	152,r16	
;	rcall	rdadc
	
rmode:	ldi	r16,1
	sts	106,r16
	ldi	r16,1
	sts	101,r16
	lds	r16,102
	sts	146,r16
	lds	r16,100
	mov	r10,r16

	mov	r7,r10

	ldi	r16,36
	sts	112,r16
	ldi	r16,1
	sts	113,r16
	ldi	r16,1
	sts	114,r16
	lds	r16,102
	sts	111,r16
	cpi	r16,0
	brne	n1110
	sts	114,r16
n1110:
	mov	r17,r7
	;sei
	rcall	dis17
bbg1:	push	r17
;	rcall	readv
;	rcall	rdadc
;	rcall	rpwr
	pop	r17
	
	sbic	pind,1
	rjmp	nmof
	
moff:	lds	r16,147
	cpi	r16,5
	breq	nmof
	ldi	r16,5
	sts	147,r16
	ldi	r16,'O'
	sts	148,r16
	rcall	motof
nmof:	mov	r10,r17
	push	r17
	rcall	bbcd
	pop	r17
;	ldi	r27,21
;	ldi	r28,$f
	push	r17
	;rcall	check
	pop	r17
 	cpi	r16,1
	brne	nr161
	rjmp	stt
	
nr161:	rcall	dly6m
	ldi	r16,':'
	sts	149,r16
	lds	r16,101
	cpi	r16,1
	breq	ld0
	
	ldi	r16,' '
	sts	149,r16
	ldi	r16,1
	rjmp	ld01
ld0:	ldi	r16,0	
ld01:	sts	101,r16

	push	r17
	lds	r17,149
	ldi	r16,$d	;blinking
	rcall	lout1
	pop	r17

	lds	r16,128
	lds	r18,127
	
	cpi	r16,0
	brne	bbg1
	cpi	r18,0
	brne	bbg1
	rjmp	ttt1


incr10:	lds	r16,106
	cpi	r16,1
	breq	ion
	cpi	r16,2
	breq	iofj
	cpi	r16,3
	breq	idrj
	cpi	r16,4
	breq	iols
	cpi	r16,5
	breq	iphs
;	cpi	r16,6
	rjmp    ipla
	rjmp	idly
	
ipla:	rjmp	ipl


iols:	rjmp	iol

iphs:	rjmp	iph

iofj:	rjmp	iof
idrj:	rjmp	idr


;-------------------------------------
idly:	push	r17
	lds	r16,209
	cpi	r16,$ff
	brne	c104d
	lds	r17,210
	cpi	r17,$ff
	brne	c104d
	ldi	r17,0
	sts	209,r17
	sts	210,r17
	
c104d:	lds	r16,209
	lds	r17,210
	cpi	r16,$58
	brne	n50d
	cpi	r17,2
	brne	n50d
	ldi	r16,0
	ldi	r17,0
	rjmp	zzz2d
n50d:	lds	r16,209
	lds	r17,210
zzz2d:	ldi	r18,1
	add	r16,r18
	ldi	r18,0
	adc	r17,r18
	sts	209,r16
	sts	210,r17
	rcall	dly200
	pop	r17
	
	rcall	disv
	sbis	pinc,3
	rjmp	idly
	
	rcall	dly200
		
	rjmp	pmde1
;------------------------------

ion:	lds	r16,100
	cpi	r16,$ff
	brne	c100
	ldi	r16,0
	sts	100,r16

c100:	lds	r16,100
	cpi	r16,144
	brne	inc100
	ldi	r16,0
	
inc100:	mov	r10,r16
	inc	r10
 	mov	r16,r10
	sts	100,r16
	rcall	dly2
	rjmp	cp21

iof:	lds	r16,102
	cpi	r16,144
	brne	c102
	ldi	r16,0
	
c102:	inc	r16
	mov	r10,r16
	sts	102,r16
	rcall	dly2
	rjmp	cp21

	
cp21:	sbis	pinc,3
	rjmp	cp21
	rcall	dly2
	rcall	dly2
	rcall	dly2
	sbis	pinc,3
	rjmp	cp21
	rjmp	pmde1	
	
	
idr:	push	r17

	rcall	load
	lds	r16,103
	cpi	r16,$ff
	brne	c103
	lds	r17,108
	cpi	r17,$ff
	brne	c103
	
	ldi	r17,0
	sts	103,r17
	sts	108,r17
	
c103:	lds	r16,103
	lds	r17,108

	cpi	r16,$2c
	brne	n30
	cpi	r17,1
	brne	n30
	ldi	r16,0
	ldi	r17,0
	rjmp	zzz
n30:	lds	r16,103
	lds	r17,108

zzz:	ldi	r18,1
	add	r16,r18
	ldi	r18,0
	adc	r17,r18
	sts	103,r16
	sts	108,r17

	rcall	store
	rcall	dly200
		
	pop	r17
	rcall	disv
	sbis	pinc,3
	rjmp	idr
	
	rcall	dly200
		
	rjmp	pmde1
	


iol:	push	r17
	rcall	load
	lds	r16,104
	cpi	r16,$ff
	brne	c104
	lds	r17,109
	cpi	r17,$ff
	brne	c104
	ldi	r17,0
	sts	104,r17
	sts	109,r17
	
c104:	lds	r16,104
	lds	r17,109
	cpi	r16,$f4
	brne	n50
	cpi	r17,1
	brne	n50
	ldi	r16,0
	ldi	r17,0
	rjmp	zzz2
n50:	lds	r16,104
	lds	r17,109
zzz2:	ldi	r18,1
	add	r16,r18
	ldi	r18,0
	adc	r17,r18
	sts	104,r16
	sts	109,r17
	rcall	store
	rcall	dly200
	
	
	
	pop	r17
	
cp2:	rcall	disv
	sbis	pinc,3
	rjmp	iol
	
	rcall	dly200
		
	rjmp	pmde1
	

iph:	push	r17
	rcall	load
	lds	r16,203
	cpi	r16,$ff
	brne	c203
	lds	r17,204
	cpi	r17,$ff
	brne	c203
	
	ldi	r17,0
	sts	203,r17
	sts	204,r17
	
c203:	lds	r16,203
	lds	r17,204

c223:	cpi	r16,$20
	brne	n303
	cpi	r17,$4e
	brne	n303
	ldi	r16,0
	ldi	r17,0
	rjmp	zzz3
n303:	lds	r16,203
	lds	r17,204

zzz3:	ldi	r18,10
	add	r16,r18
	ldi	r18,0
	adc	r17,r18
	sts	203,r16
	sts	204,r17
	rcall	store
	rcall	dly200	
	pop	r17
	rcall	disv
	sbis	pinc,3
	rjmp	iph
	
	rcall	dly200	
	

	rjmp	pmde1
	
ipl:	push	r17
	rcall	load
	lds	r16,205
	cpi	r16,$ff
	brne	c205
	lds	r17,206
	cpi	r17,$ff
	brne	c205
	
	ldi	r17,0
	sts	205,r17
	sts	206,r17	
c205:	lds	r16,205
	lds	r17,206

vvd:	cpi	r16,$20
	brne	n305
	cpi	r17,$4e
	brne	n305
	ldi	r16,0
	ldi	r17,0
	rjmp	zzz35
n305:	lds	r16,205
	lds	r17,206

zzz35:	ldi	r18,10
	add	r16,r18
	ldi	r18,0
	adc	r17,r18
	sts	205,r16
	sts	206,r17
	rcall	store
	rcall	dly200	
	pop	r17
	rcall	disv
	sbis	pinc,3
	rjmp	ipl
	
	rcall	dly200	
	rjmp	pmde1











;----------------------------------------------------

decr10:	lds	r16,106
	cpi	r16,1
	breq	don
	cpi	r16,2
	breq	dof
	cpi	r16,3
	breq	daa

	cpi	r16,4
	breq	daa2
		
	cpi	r16,5
	breq	dphr
	cpi	r16,6
	breq	dpll
	rjmp	ddlyt



dpll:	rjmp	dpl	

dphr:	rjmp	dph

daa:	rjmp	ddr
daa2:	rjmp	dol

don:	lds	r16,100
	cpi	r16,$ff
	brne	dc100
	ldi	r16,0
	sts	100,r16

dc100:	lds	r16,100
	cpi	r16,0
	brne	dnc100
	ldi	r16,145
		
dnc100:	mov	r10,r16
	dec	r10
	mov	r16,r10
	sts	100,r16
	rcall	dly2
	rjmp	dcp21

dof:	lds	r16,102
	cpi	r16,$ff
	brne	dc102
	ldi	r16,145
	
dc102:	cpi	r16,0
	brne	d16
	ldi	r16,145
d16:	dec	r16
	mov	r10,r16
	sts	102,r16
	rcall	dly2
	
dcp21:	sbis	pinc,5
	rjmp	dcp21
	rcall	dly2
	rcall	dly2
	rcall	dly2

	rcall	dly20
	rcall	dly20
	rcall	dly20
	rcall	dly20	

	sbis	pinc,5
	rjmp	cp21
	
	rcall	dly20
	rcall	dly20
	rcall	dly20
	rcall	dly20	
	
	
	rcall	dly20
	rcall	dly20
	rcall	dly20
	rcall	dly20	
	
	rjmp	pmde1	
	
	
	
	
ddr:	push	r17
	rcall	load
	lds	r16,103
	cpi	r16,$ff
	brne	dc103
	lds	r17,108
	cpi	r17,$ff
	brne	dc103
	
	ldi	r17,1
	ldi	r16,$2d
	
	sts	108,r17
	sts	103,r16


dc103:	lds	r16,103
	lds	r17,108

	cpi	r16,0
	brne	dn30
	cpi	r17,0
	brne	dn30
	ldi	r16,$2c
	ldi	r17,1
	rjmp	dzzz
dn30:	lds	r16,103
	lds	r17,108

dzzz:	ldi	r18,1
	sub	r16,r18
	ldi	r18,0
	sbc	r17,r18
	sts	103,r16
	sts	108,r17
	rcall	store
	rcall	dly200
	pop	r17
	rcall	disv
	sbis	pinc,5
	rjmp	ddr
	
	
	rcall	dly200
	
		
	
	rjmp	pmde1
	
	
	


dol:	push	r17
	rcall	load
	lds	r16,104
	cpi	r16,$ff
	brne	dc104
	lds	r17,109
	cpi	r17,$ff
	brne	dc104
	ldi	r17,1
	ldi	r16,$f5
	sts	109,r17
	sts	104,r16
dc104:	lds	r16,104
	lds	r17,109
	cpi	r16,0
	brne	dn50
	cpi	r17,0
	brne	dn50
	ldi	r16,$f4
	ldi	r17,1
	rjmp	dzzz2
dn50:	lds	r16,104
	lds	r17,109
dzzz2:	ldi	r18,2
	sub	r16,r18
	ldi	r18,0
	sbc	r17,r18
	sts	104,r16
	sts	109,r17
	rcall	store
	rcall	dly200
		
	pop	r17
	
	rcall	disv
	sbis	pinc,5
	rjmp	dol
	
	rcall	dly200
	
	rjmp	pmde1




dph:	push	r17
	rcall	load
	lds	r16,203
	cpi	r16,$ff
	brne	dc204
	lds	r17,204
	cpi	r17,$ff
	brne	dc204
	ldi	r17,$2a
	ldi	r16,$4e
	rjmp	dcc24
dc204:	lds	r16,203
	lds	r17,204
dcc24:	cpi	r16,0
	brne	dn50p
	cpi	r17,0
	brne	dn50p
	ldi	r16,$2a
	ldi	r17,$4e
	rjmp	dzzz2p
dn50p:	lds	r16,203
	lds	r17,204
dzzz2p:	ldi	r18,10
	sub	r16,r18
	ldi	r18,0
	sbc	r17,r18
	sts	203,r16
	sts	204,r17
	rcall	store
	rcall	dly200
	pop	r17
	
	rcall	disv
	sbis	pinc,5
	rjmp	dph
	
	rcall	dly200
	
	rjmp	pmde1


dpl:	push	r17
	rcall	load
	lds	r16,205
	cpi	r16,$ff
	brne	dc205
	lds	r17,206
	cpi	r17,$ff
	brne	dc205
	ldi	r17,$2a
	ldi	r16,$4e
	
dc205:	lds	r16,205
	lds	r17,206
	cpi	r16,0
	brne	dn50p1
	cpi	r17,0
	brne	dn50p1
	ldi	r16,$20
	ldi	r17,$4e
	rjmp	dzzz2p1
dn50p1:	lds	r16,205
	lds	r17,206
dzzz2p1:
	ldi	r18,10
	sub	r16,r18
	ldi	r18,0
	sbc	r17,r18
	sts	205,r16
	sts	206,r17
	rcall	store
	rcall	dly200
	pop	r17
	
	rcall	disv
	sbis	pinc,5
	rjmp	dpl
	rcall	dly200
	rjmp	pmde1


ddlyt:	push	r17
	lds	r16,209
	cpi	r16,$ff
	brne	dc104d
	lds	r17,210
	cpi	r17,$ff
	brne	dc104d
	ldi	r17,2
	ldi	r16,$58
	
dc104d:	lds	r16,209
	lds	r17,210
	cpi	r16,0
	brne	dn50d
	cpi	r17,0
	brne	dn50d
	ldi	r16,$58
	ldi	r17,2
	rjmp	dzzz2d
dn50d:	lds	r16,209
	lds	r17,210
dzzz2d:	ldi	r18,2
	sub	r16,r18
	ldi	r18,0
	sbc	r17,r18
	sts	209,r16
	sts	210,r17

	rcall	dly200
		
	pop	r17
	
	rcall	disv
	sbis	pinc,5
	rjmp	ddlyt
	
	rcall	dly200
	
	rjmp	pmde1













;---------------------------------------------	



dmsg2:	ldi	zh,high(msg12<<1)
	ldi	zl,low(msg12<<1)
	ldi	r16,$40
	rjmp	cptt
	
	
	

dmsg3:	ldi	zh,high(msg13<<1)
	ldi	zl,low(msg13<<1)
	ldi	r16,$0
	rjmp	cptt
	
	

dmsg5:	ldi	zh,high(msg15<<1)
	ldi	zl,low(msg15<<1)
	ldi	r16,$0
	rjmp	cptt
		
	

dmsg4:	ldi	zh,high(msg14<<1)
	ldi	zl,low(msg14<<1)
	ldi	r16,$40
	rjmp	cptt
	


dmsg1:	ldi	zh,high(msg11<<1)
	ldi	zl,low(msg11<<1)
	
cptt:
ddf:	mov	r3,r16
	ldi	r19,16
ncc:	lpm	r17,z+
	mov	r16,r3
	rcall	lout1
	inc	r3
	dec	r19
	cpi	r19,0
	brne	ncc
	ret












	
; LCD INITIALIZATION
lcdint:	rcall	lcdo
	rcall	lcdo
	rcall	lcdo
	ldi	r16,$38
	rcall	lcdo1
	ldi	r16,$e
	rcall	lcdo1
clear:	
	ldi	r16,1
	rcall	lcdo1
	ldi	r16,0
	rcall	lcdo1
	ret

lcdo:	ldi	r16,$30
lcdo1:	out	portb,r16
	sbi	portd,5
	rcall	dly22
	rcall	dly22
	cbi	portd,5
	ret
;++++++++++++++++++++++++++++++
lout:	out	portb,r16
	sbi	portd,5
	rcall	dly22
	rcall	dly22
	cbi	portd,5
	ret	

lout1:	push	r16
	ldi	r18,$80
	or	r16,r18
	out	portb,r16
	sbi	portd,5
	rcall	dly22
	rcall	dly22
	cbi	portd,5
	
	mov	r16,r17
	out	portb,r16
	sbi	portd,6
	sbi	portd,5
	rcall	dly22
	rcall	dly22
	cbi	portd,5
	cbi	portd,6
	pop	r16
	ret
	























load:	
	lds	r16,400
	ldi	r17,8
	mul	r16,r17	
	lds	r16,401
	add	r0,r16
	ldi	r16,0
	adc	r1,r16

	ldi	r16,$f4
	add	r0,r16
	ldi	r16,1
	adc	r1,r16

	mov	r26,r0
	mov	r27,r1
	ld	r16,x+
	ld	r17,x+

	lds	r18,106
	cpi	r18,3
	brne	c1064
	sts	103,r16
	sts	108,r17
	ret
c1064:	cpi	r18,4
	brne	c1065
	sts	104,r16
	sts	109,r17
	ret

c1065:	cpi	r18,5
	brne	c1066
	sts	203,r16
	sts	204,r17
	ret

c1066:	cpi	r18,6
	brne	c1067
	sts	205,r16
	sts	206,r17
c1067:	ret



store:
	push	r16
	push	r17

	lds	r16,400
	ldi	r17,8
	mul	r16,r17	
	lds	r16,401
	add	r0,r16
	ldi	r16,0
	adc	r1,r16

	ldi	r16,$f4
	add	r0,r16
	ldi	r16,1
	adc	r1,r16

	mov	r26,r0
	mov	r27,r1
	pop	r17
	pop	r16
	st	x+,r16
	st	x+,r17
	ret


	
disv:	lds	r16,106
	cpi	r16,1
	brne	nd1
	lds	r16,100
	rcall	dis100
	ret
	
nd1:	cpi	r16,2
	brne	nd2
	lds	r16,102
	mov	r10,r16
	rcall	dis102
	ret
		
nd2:	push	r16
	rcall	load
	pop	r16

	cpi	r16,3
	brne	nd3
	lds	r16,103
	push	r17
	lds	r17,108
                   
discc:	rcall	bbcdn
	push	r16
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$44
	rcall	lout1
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$45
	rcall	lout1
	
	ldi	r17,'.'
	ldi	r16,$46
	rcall	lout1
		
	pop	r17
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$47
	rcall	lout1
		
	ldi	r17,'A'
	ldi	r16,$49
	rcall	lout1
	
	ldi	r17,'m'
	ldi	r16,$4a
	rcall	lout1
	
	ldi	r17,'p'
	ldi	r16,$4b
	rcall	lout1
	pop	r17
	ret

nd3:	cpi	r16,4
	brne	nd4
	lds	r16,104
	push	r17
	lds	r17,109
	rjmp	discc




nd4:	cpi	r16,5
	brne	nd5

	lds	r16,203
	push	r17
	lds	r17,204
	rjmp	dispr

nd5:	cpi	r16,6
	brne	nd6

	lds	r16,205
	push	r17
	lds	r17,206

dispr:	push	r13
	rcall	bbcd5
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13
	mov	r17,r29
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13	
	mov	r17,r30
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13
	mov	r17,r31	
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	pop	r13
	pop	r17
	ret
	
	
nd6:	lds	r16,209
	push	r17
	lds	r17,210
                   
	rcall	bbcdn
	push	r16
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$44
	rcall	lout1
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$45
	rcall	lout1
	
	pop	r17
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$46
	rcall	lout1
		
	ldi	r17,'S'
	ldi	r16,$49
	rcall	lout1
	
	ldi	r17,'e'
	ldi	r16,$4a
	rcall	lout1
	
	ldi	r17,'c'
	ldi	r16,$4b
	rcall	lout1
	pop	r17
	ret





















	
dsph:	lds	r16,203
	push	r17
	lds	r17,204
	rjmp	dspwr
	
dspl:	lds	r16,205
	push	r17
	lds	r17,206

dspwr:	push	r13
	rcall	bbcd5
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout12
	inc	r13
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout12
	inc	r13
	mov	r17,r29
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout12
	inc	r13	
	mov	r17,r30
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout12
	inc	r13
	mov	r17,r31	
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout12
	pop	r13
	pop	r17
	ret
	
	
	
	
	
	
	
	
	
	
	


dly20:	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	
	
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	
	
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	
	
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	ret







dly200:	rcall	dly20
	rcall	dly20
	rcall	dly20
	rcall	dly20	
	rcall	dly20
	rcall	dly20
	rcall	dly20
	rcall	dly20	
	
	
	
	rcall	dly20
	rcall	dly20
	rcall	dly20
	rcall	dly20	
	
	
	rcall	dly20
	rcall	dly20
	rcall	dly20
	rcall	dly20	
	ret




dis100:	lds	r16,100

	ldi	r17,10
cdis:	mul	r16,r17
	ldi	r17,00

	mov	r18,r1
	mov	r16,r0

s60:	subi	r16,60
	sbci	r18,00
	brcs	ssub
	inc	r17
	rjmp	s60
ssub:	
	ldi	r19,60
	add	r16,r19
	ldi	r19,0
	adc	r18,r19


	push	r16
	mov	r10,r17
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$43
	rcall	lout1
		
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$44
	rcall	lout1

	
	
	ldi	r17,':'
	ldi	r16,$45
	rcall	lout1
	
	pop	r16
	mov	r10,r16
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$46
	rcall	lout1
		
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$47
	rcall	lout1
	ret

	
dis102:	lds	r16,102
	ldi	r17,5
	rjmp	cdis
	
	ldi	r17,00
s602:	subi	r16,60
	brcs	ssub2
	inc	r17
	rjmp	s602
ssub2:	ldi	r18,60
	add	r16,r18
	ldi	r18,$30
	add	r17,r18
	push	r16
	ldi	r16,$44
	rcall	lout1
	
	ldi	r17,':'
	ldi	r16,$45
	rcall	lout1
	
	pop	r16
	mov	r10,r16
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$46
	rcall	lout1
		
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$47
	rcall	lout1
	ret

	
	
	
	
	
	
	
doft:	lds	r16,102

	ldi	r17,5
	mul	r16,r17
	ldi	r17,00

	mov	r18,r1
	mov	r16,r0

sd60:	subi	r16,60
	sbci	r18,00
	brcs	sdsub
	inc	r17
	rjmp	sd60
sdsub:	
	ldi	r19,60
	add	r16,r19
	ldi	r19,0
	adc	r18,r19
	push	r16
	mov	r10,r17
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$4b
	rcall	lout12
		
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$4c
	rcall	lout12

	
	
	ldi	r17,':'
	ldi	r16,$4d
	rcall	lout12
	
	pop	r16
	mov	r10,r16
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$4e
	rcall	lout12
		
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$4f
	rcall	lout12
	ret
	
	
	
	
	
	
	
	
	
	
;-------------------------------

dis17:	push	r17

	lds	r18,127
	lds	r16,128
	ldi	r17,0
	
s60e1:	subi	r16,60
	sbci	r18,00
	brcs	ssube1
	inc	r17
	rjmp	s60e1
ssube1:	
	ldi	r19,60
	add	r16,r19
	ldi	r19,0
	adc	r18,r19
	
	mov	r10,r17
	rcall	bbcd

	push	r16
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$b
	rcall	lout1
	
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$c
	rcall	lout1
	
	lds	r17,149
	ldi	r16,$d
	rcall	lout1
	
	pop	r16
	mov	r10,r16
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$e
	rcall	lout1
	
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$f
	rcall	lout1
	pop	r17
	ret
	
	
	
	
;-----------------------------------















d100:	lds	r18,127
	lds	r16,128
	ldi	r17,0
	
s60e:	subi	r16,60
	sbci	r18,00
	brcs	ssube
	inc	r17
	rjmp	s60e
ssube:	
	ldi	r19,60
	add	r16,r19
	ldi	r19,0
	adc	r18,r19

	push	r16
	mov	r10,r17
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$b
	rcall	lout12
		
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$c
	rcall	lout12
	
	ldi	r17,':'
	ldi	r16,$d
	rcall	lout12
	
	pop	r16
	mov	r10,r16
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$e
	rcall	lout12
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$f
	rcall	lout12
		
	ret	
	
;---------------------------------	





























	push	r16
	ldi	r16,$4c
	rcall	lout1
	
	ldi	r17,':'
	ldi	r16,$4d
	rcall	lout1
	
	pop	r16
	mov	r10,r16
	rcall	bbcd
	
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$4e
	rcall	lout1
	
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$4f
	rcall	lout1
	ret
	
inc106: lds	r16,106
	cpi	r16,1
	brne	cr162
	inc	r16
	sts	106,r16
	rjmp	cpt
	
cr162:	cpi	r16,2
	brne	cr163
	ldi	r16,1
	sts	106,r16
	ldi	r16,0
	sts	401,r16

	rjmp	cpt

cr163:	cpi	r16,3
	brne	cr164
	ldi	r16,1
	sts	106,r16

	ldi	r16,2
	sts	401,r16

	rjmp	cpt
	
	
cr164:	cpi	r16,4
	brne	cr165
	ldi	r16,5
	sts	106,r16
	ldi	r16,4
	sts	401,r16

	rjmp	cpt	


	
cr165:	cpi	r16,5
	brne	cr166
	ldi	r16,6
	sts	106,r16
	ldi	r16,6
	sts	401,r16
	rjmp	cpt	

	
cr166:	lds	r16,400
	cpi	r16,18
	breq	zzxx
	inc	r16
	sts	400,r16
	ldi	r16,3
	sts	106,r16
	ldi	r16,0
	sts	401,r16
	rjmp	cpt


zzxx:	ldi	r16,0
	sts	400,r16
	ldi	r16,1
	sts	106,r16
	rjmp	cpt


	cpi	r16,6
	brne	cr167
	ldi	r16,7
	sts	106,r16
	rjmp	cpt
	
cr167:	ldi	r16,1
	sts	106,r16	

cpt:	rcall	clear
	rcall	dismsg
cpc3:	sbis	pinc,3
	rjmp	cpc3
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rcall	dly2
	rjmp	pmde1


zdecr10:
	cpse	r12,r10
	rjmp	dec100
	mov	r10,r11
	inc	r10
dec100:
	dec	r10
	rcall	dly1
	rcall	dly1
	rjmp	pmde1

;		mov	r3,r2
;		sub	r3,r7
;		brcs retpt
;		cbi	portc,6
;		ret
;retpt:	sbi	portc,6
;retpth:	ret



dismsg:	lds	r16,106

	cpi	r16,1
	breq	msg1
	
	cpi	r16,2
	breq	msg2
	

	cpi	r16,3
	breq	msg3
	cpi	r16,4	
	breq	msg4
	cpi	r16,5
	breq	msg5
	cpi	r16,6
	breq	msg6
	rcall	itdmsg
	ret
	
	
	
msg5:	rcall	phmsg
	rcall	disvr
	ret
	
msg6:	rcall	plmsg
	rcall	disvr
	ret

msg4:	rcall	olcmsg
	rcall	disvr
	ret
	
	
	
	
msg3:	rcall	drcmsg
	rcall	disvr
	ret
msg1:	
	rcall	ontmsg
	ret
msg2:	
	rcall	oftmsg
	ldi	r26,23
	ret
	

wreep:	cli
	sbic	eecr,eewe
	rjmp	wreep
	ldi	r18,0
	ldi	r17,5
	lds	r16,100
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	
	
wreep2:	
	sbic	eecr,eewe
	rjmp	wreep2
	ldi	r18,0
	ldi	r17,6
	lds	r16,102
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	

		ldi	r26,$f4
		ldi	r27,1
		ldi	r16,7
		ldi	r17,152    ; :19x 8
wreep3:	
		sbic	eecr,eewe
		rjmp	wreep3


		push	r17
		push	r16
		ldi	r18,0
		mov	r17,r16
		out	eearh,r18
		out	eearl,r17
		ld	r16,x+		
		out	eedr,r16
		sbi	eecr,eemwe
		sbi	eecr,eewe
		pop	r16
		pop	r17
		inc	r16
		dec	r17
		cpi	r17,0
		brne	wreep3
	
		ret


























	
	
wreep4:	
	
	sbic	eecr,eewe
	rjmp	wreep4
	ldi	r18,0
	ldi	r17,8
	lds	r16,104
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	
	;sei


wreep5:	
	
	sbic	eecr,eewe
	rjmp	wreep5
	ldi	r18,0
	ldi	r17,9
	lds	r16,108
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	
	;sei




wreep6:	
	
	sbic	eecr,eewe
	rjmp	wreep6
	ldi	r18,0
	ldi	r17,10
	lds	r16,109
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	
	;sei





wreep7:	
	
	sbic	eecr,eewe
	rjmp	wreep7
	ldi	r18,0
	ldi	r17,11
	lds	r16,203
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	


wreep8:	
	
	sbic	eecr,eewe
	rjmp	wreep8
	ldi	r18,0
	ldi	r17,12
	lds	r16,204
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	
	
	
	
	

wreep9:	
	
	sbic	eecr,eewe
	rjmp	wreep9
	ldi	r18,0
	ldi	r17,13
	lds	r16,205
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
		
	
	
	

wreep10:	
	
	sbic	eecr,eewe
	rjmp	wreep10
	ldi	r18,0
	ldi	r17,14
	lds	r16,206
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe




wreep11:	
	
	sbic	eecr,eewe
	rjmp	wreep11
	ldi	r18,0
	ldi	r17,15
	lds	r16,209
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe


wreep12:	
	
	sbic	eecr,eewe
	rjmp	wreep12
	ldi	r18,0
	ldi	r17,16
	lds	r16,210
	out	eearh,r18
	out	eearl,r17
	out	eedr,r16
	sbi	eecr,eemwe
	sbi	eecr,eewe
	ret


rdeep:	
		cli
		sbic	eecr,eewe
		rjmp	rdeep

		ldi	r18,0
		ldi	r17,5

		out	eearh,r18
		out	eearl,r17
		sbi	eecr,eere
		in	r16,eedr
		sts	100,r16
		
		
		
rdeep2:		
		sbic	eecr,eewe
		rjmp	rdeep2

		ldi	r18,0
		ldi	r17,6

		out	eearh,r18
		out	eearl,r17
		sbi	eecr,eere
		in	r16,eedr
		sts	102,r16
		

		ldi	r26,$f4
		ldi	r27,1
		ldi	r16,7
		ldi	r17,152    ; :19x 8



rdeep3:		ret	
		sbic	eecr,eewe
		rjmp	rdeep3


		push	r17
		push	r16
		ldi	r18,0
		mov	r17,r16
		out	eearh,r18
		out	eearl,r17
		sbi	eecr,eere
		in	r16,eedr
		st	x+,r16
		pop	r16
		pop	r17
		inc	r16
		dec	r17
		cpi	r17,0
		brne	rdeep3
	

		ret


motf1e:		rjmp	motf1	

dsetv:		rcall	setval

dset1:		sbis	pinc,5
		rjmp	dset1
		rcall	clear

check:		sbis	pinc,5
		rjmp	dsetv
		;ldi	r16,'D'
	;	sts	148,r16
	
		rcall	rdadc
;		lds	r16,144
;		cpi	r16,50
;		brne	nof56
		rjmp	nof5


nof56:	;	lds	r16,103
	;	cpi	r16,0
	;	brne	cddr
	;	lds	r16,108
	;	cpi	r16,0
	;	brne	cddr
	;	rjmp	cool





cddr:		ldi	r16,'D'
		sts	148,r16
	
		lds	r16,133
		mov	r2,r16
		lds	r16,103
		sub	r16,r2
		
		
		lds	r16,134
		mov	r2,r16
		lds	r16,108
		sbc	r16,r2
			
		breq	motf1e
		brcs	motf1e
		ldi	r16,0
		sts	153,r16


cool:		ldi	r16,'O'
		sts	148,r16
	
		lds	r16,133	
		mov	r2,r16
		lds	r16,104
		sub	r16,r2
		
		lds	r16,134	
		mov	r2,r16
		lds	r16,109
		sbc	r16,r2
				
	;	breq	motf1ds
	;	brcs	motf1ds
		
		ldi	r16,0
		sts	144,r16
		sts	145,r16		

cwf:		lds	r16,140
		cpi	r16,1
		brne	s140	

		ldi	r17,'u'
		ldi	r16,5
		rcall	lout1
		sbis	pind,2
		rjmp	nofqq
	
;		lds	r16,151
;		cpi	r16,5
;		breq	nw
;		inc	r16
;		sts	151,r16
;		rjmp	nofq
	
nw:		ldi	r16,0
		sts	151,r16
		sts	140,r16
		ldi	r16,'W'
		sts	148,r16
		lds	r16,159
		cpi	r16,1
		breq	zz

		rcall	mnw
		ldi	r16,1
		sts	159,r16
zz:		lds	r16,209
		sts	141,r16
		lds	r16,210
		sts	143,r16
		rjmp	nofq
		
s140:		lds	r16,141
		lds	r17,143
		subi	r16,1
		sts	141,r16
		sbci	r17,0
		sts	143,r17
		cpi	r16,0
		brne	nofq
		cpi	r17,0
		brne	nofq
		ldi	r16,1
		sts	140,r16
		ldi	r16,0
nof:		ret


nofq:		ldi	r16,0
		ret

nofqq:		ldi	r16,0
		sts	151,r16
		ret


		

motf1d:		rjmp	motf1


nof5:		ldi	r16,'c'
		sts	148,r16
	
		lds	r16,103
		cpi	r16,0
		brne	cdt
		lds	r16,108
		cpi	r16,0
		brne	cdt
		rjmp	col
		
cdt:		lds	r16,133
		subi	r16,10
		lds	r16,134
		sbci	r16,0
;		brcs	nofq
	
cmdr:		lds	r16,133	
		mov	r2,r16
		lds	r16,103
		sub	r16,r2
	
		lds	r16,134	
		mov	r2,r16
		lds	r16,108
		sbc	r16,r2
				
;		breq	motf133
		brcc	motf133
	
		ldi	r16,0
		sts	153,r16
		rjmp	col
		
motf133:	rjmp	motf13			

col:		ldi	r16,'C'
		sts	148,r16

;		lds	r16,104
;		cpi	r16,0
;		brne	cdt1
;		lds	r16,109
;		cpi	r16,0
;		brne	cdt1
;		rjmp	chp

cdt1:		lds	r16,133	
		mov	r2,r16
		lds	r16,104
		sub	r16,r2
				
		lds	r16,134	
		mov	r2,r16
		lds	r16,109
		sbc	r16,r2
				
;		breq	motf122
		brcs	motf122

		ldi	r16,0
		sts	142,r16

		rjmp	chp
motf122:	rjmp	motf12


chp:		ldi	r16,'P'
		sts	148,r16
	

;		lds	r16,203
;		cpi	r16,0
;		brne	cdt2
;		lds	r16,204
;		cpi	r16,0
;		brne	cdt2
;		rjmp	cplo

cdt2:		lds	r16,208	
		mov	r2,r16
		lds	r16,203
		sub	r16,r2
				
		lds	r16,207	
		mov	r2,r16
		lds	r16,204
		sbc	r16,r2
				
;		breq	motf15
		brcs	motf15

		ldi	r16,0
		sts	154,r16

cplo:		ldi	r16,'p'
		sts	148,r16
	
		lds	r16,205
		cpi	r16,0
		brne	cdt3
		lds	r16,206
		cpi	r16,0
		brne	cdt3
		rjmp	cov
	
cdt3:
		lds	r16,208	
		mov	r2,r16
		lds	r16,205
		sub	r16,r2
				
		lds	r16,207	
		mov	r2,r16
		lds	r16,206
		sbc	r16,r2
				
;		breq	motf16
		brcc	motf16

		ldi	r16,0
		sts	155,r16

cov:		rjmp	cwf
		
		ret		


motf13:		lds	r16,153
		cpi	r16,3
		breq	mof71
		inc	r16
		sts	153,r16
		ldi	r16,0
		ret


		
mof71:		ldi	r16,0
		sts	153,r16
mnw:		rcall	mof77
		ldi	r16,0
		ret
	









motf12:		lds	r16,142
		cpi	r16,1
		breq	mof7
		inc	r16
		sts	142,r16
		ldi	r16,0
		ret



motf15:		lds	r16,154
		cpi	r16,3
		breq	mof72
		inc	r16
		sts	154,r16
		ldi	r16,0
		ret

motf16:		lds	r16,155
		cpi	r16,3
		breq	mof73
		inc	r16
		sts	155,r16
		ldi	r16,0
		ret

motf:		lds	r16,145
		cpi	r16,3
		breq	mof1
		inc	r16
		sts	145,r16
		ldi	r16,0
		ret
	
mof1:		rcall	motof
		ldi	r16,1
		ret			

motf1:		lds	r16,144
		cpi	r16,3
		breq	mof
		inc	r16
		sts	144,r16
		ldi	r16,0
		ret
		
mof:		ldi	r16,50
		sts	144,r16
		rcall	motof
		ldi	r16,0
		ret
				
		
mof7:		ldi	r16,0
		sts	142,r16
		rcall	mof77
		ldi	r16,0
		ret

	
mof72:		ldi	r16,0
		sts	154,r16
		rcall	mof77
		ldi	r16,0
		ret
	
mof73:		ldi	r16,0
		sts	155,r16
		rcall	mof77
		ldi	r16,0
		ret
		
dly10:  	ldi	r17,10
		;sei
b1bg:		push	r17
		rcall	dly1m
		pop	r17
		subi	r17,1
		brcc	b1bg
		ret


dly:	
	
backk:
	ldi	r25,250
back22:
	subi	r25,1
	brcc	back22
	ldi	r25,250
back23:
	subi	r25,1
	brcc	back23
	ldi	r25,250
back24:
	subi	r25,1
	brcc	back24
	
dly2:	
	ldi	r25,250
back25:
	subi	r25,1
	brcc	back25
	ldi	r25,250
back26:
	subi	r25,1
	brcc	back26
	ret						


dly1:
;	rcall	dly
;	rcall	dly
;	rcall	dly


;	rcall	dly
;	rcall	dly
;	rcall	dly
;
;	rcall	dly
;	rcall	dly
;	rcall	dly

;	rcall	dly
;	rcall	dly
;	rcall	dly
;	rcall	dly
	
	
	
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly

	rcall	dly
	rcall	dly
	rcall	dly


	rcall	dly
	rcall	dly
	rcall	dly

	rcall	dly
	rcall	dly
	rcall	dly

	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly



	rcall	dly
	rcall	dly
	rcall	dly


	rcall	dly
	rcall	dly
	rcall	dly

	rcall	dly
dly105:	rcall	dly
	rcall	dly

	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly

	rcall	dly
	rcall	dly
	rcall	dly


	rcall	dly
	rcall	dly
	rcall	dly
	
	
	
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
;	rcall	dly
;	rcall	dly
;	rcall	dly


dly22:
;	rcall	dly
;	rcall	dly
	rcall	dly
	rcall	dly
	ret




dly1m:		rcall	dly1
		rcall	dly1
		rcall	dly1
		rcall	dly1
		
		rcall	dly1
		rcall	dly1
		rcall	dly1
		rcall	dly1
;
; 	    	rcall	dly1
;		rcall	dly1
;		rcall	dly1
;		rcall	dly1
;		rcall	dly1

;		rcall	dly1
;		rcall	dly1
;		rcall	dly1
;		rcall	dly1
;		rcall	dly1
		ret



moton:	;cbi	portd,3
	;rcall	dly1m
	;rcall	dly1m
	;sbi	portd,3
	
	ldi	r16,0
	out	portb,r16
	sbi	portd,7
	rcall	vdly
	rcall	vdly
	cbi	portd,7
	rcall	dly1m
	rcall	dly1m
	ldi	r16,$6
	out	portb,r16

	sbi	portd,7
	rcall	vdly
	rcall	vdly
	cbi	portd,7	
	
;	rjmp	moton

;	ldi	r16,'M'
;	sts	148,r16

	
	ldi	r16,0
	sts	144,r16
	sts	145,r16
	sts	147,r16
	sts	159,r16
	
	
	ret
	

mof77:	
	lds	r16,159
	cpi	r16,0
	breq	mf78
	ret



mf78:	ldi	r16,1
	sts	159,r16
	ldi	r16,7
	out	portb,r16
	sbi	portd,7
	rcall	vdly
	cbi	portd,7
	rcall	dly1m
	ldi	r16,7
	out	portb,r16
		
	sbi	portd,7
	rcall	vdly
	cbi	portd,7


;	sbi	portd,2
;	rcall	dly1m
;	rcall	dly1m
;	cbi	portd,2
	
	push	r17	

	
dd18:	ldi	r17,'M'
	ldi	r16,0
	rcall	lout1
	ldi	r17,'F'
	ldi	r16,1
	rcall	lout1
	lds	r17,148
	ldi	r16,2
	rcall	lout1
	lds	r16,127	;add 5 sec
	cpi	r16,0
	brne	nad5
	lds	r16,128
	subi	r16,5
	brcc	nad5
	lds	r17,128
	ldi	r16,5
	add	r16,r17
	sts	128,r16
nad5:	pop	r17
	ret
	
motof:	lds	r16,152
	cpi	r16,1
	brne	mff

	ldi	r16,7
	out	portb,r16
	sbi	portd,7
	rcall	vdly
	cbi	portd,7
	
	rcall	dly1m
	ldi	r16,7
	out	portb,r16
	
	sbi	portd,7
	rcall	vdly
	cbi	portd,7

;	sbi	portd,2
;	rcall	dly1m
;	rcall	dly1m
;	cbi	portd,2
	
	push	r17	
	ldi	r17,'M'
	ldi	r16,0
	rcall	lout1
	ldi	r17,'F'
	ldi	r16,1
	rcall	lout1
	lds	r17,148
	ldi	r16,2
	rcall	lout1	
		
	pop	r17

	ldi	r16,0
	sts	152,r16
mff:	ret


dly5m:	ldi	r16,36
	sts	112,r16
	ldi	r16,5
	sts	113,r16
	ldi	r16,1
	sts	106,r16
	
	ldi	r16,1
	sts	101,r16

red5m:	lds	r16,113
	mov	r10,r16
	rcall	bbcd
	rcall	dis5m
	rcall	dly1m

	lds	r16,101
	cpi	r16,1
	breq	ld01q
	ldi	r16,1
	rjmp	ld011
ld01q:	ldi	r16,0	
ld011:	sts	101,r16
	sbis	pind,0
	rjmp	ppm
crdc:	sbis	pinc,4
	rjmp	ppm2
;	rcall	rdadc
crdc1:	lds	r16,112
	dec	r16
	sts	112,r16
	cpi	r16,0
	brne	red5m
	ldi	r16,36
	sts	112,r16
	
	lds	r16,113
	dec	r16
	sts	113,r16
	cpi	r16,0
	brne	red5m
	ldi	r16,0
	ret

ppm:	rcall	dly1m
	sbic	pind,0
	rjmp	crdc
	
	rcall	dly1m
	sbic	pind,0
	rjmp	crdc
	
	rcall	dly1m
	sbic	pind,0
	rjmp	crdc
	
	
	rcall	dly1m
	sbic	pind,0
	rjmp	crdc
	
	rcall	dly1m
	sbic	pind,0
	rjmp	crdc
	
	ldi	r16,1
	ret
	
ppm2:	rcall	dly
	rcall	dly
	sbic	pinc,4
	rjmp	crdc1
	ldi	r16,2
	ret

dly6m:;	rcall	dly1m
	push	r17
	rcall	check
	pop	r17
	lds	r16,112
	dec	r16
	dec	r16	;every  2 sec
	sts	112,r16
	cpi	r16,0
	brne	nd113
	ldi	r16,36
	sts	112,r16
	rcall	dec17
	rcall	dis17
	lds	r18,129
	lds	r16,130
	cpi	r16,0
	brne	dr16
	cpi	r18,0
	brne	dr16
	rjmp	nd113
	
dr16:	subi	r16,1
	sbci	r18,0
	sts	130,r16
	sts	129,r18
	cpi	r16,0
	brne	nd113
	cpi	r18,0
	brne	nd113
	ldi	r16,' '
	sts	148,r16
	rcall	motof
nd113:	ret
	

dec17:	lds	r18,127
	lds	r16,128
	subi	r16,1
	sbci	r18,0
	sts	127,r18
	sts	128,r16
	ret


bbcd:	
	mov	r17,r10
	ldi	r19,00

	ldi	r20,10
	ldi	r21,0
	rcall	subdta
	mov	r27,r22

	ldi	r20,1
	ldi	r21,0
	rcall	subdta
	mov	r28,r22
	ret
	

bbcdn:	mov	r19,r17
	mov	r17,r16
	
	ldi	r20,100
	ldi	r21,0
	rcall	subdta
	mov	r27,r22

	ldi	r20,10
	ldi	r21,0
	rcall	subdta
	mov	r28,r22
	
	
	ldi	r20,1
	ldi	r21,0
	rcall	subdta
	mov	r16,r22
	ret

bbcd5:	mov	r19,r17
	mov	r17,r16
		
	ldi	r20,$10
	ldi	r21,$27
	rcall	subdta
	mov	r27,r22
	
	ldi	r20,$e8
	ldi	r21,3
	rcall	subdta
	mov	r28,r22
	
	ldi	r20,100
	ldi	r21,0
	rcall	subdta
	mov	r29,r22

	ldi	r20,10
	ldi	r21,0
	rcall	subdta
	mov	r30,r22
	
	
	ldi	r20,1
	ldi	r21,0
	rcall	subdta
	mov	r31,r22
	ret	
	
	
	
	
	
	


dis5m:	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$46
	rcall	lout1
	
	
	ldi	r17,'.'
	ldi	r16,$47
	rcall	lout1
		
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$48
	rcall	lout1
	ret	
	
	
	
	
	
	
	
	
	
	
	
	


disadc: ret
	ldi	r19,0
	push	r17
	lds	r17,133
	lds	r19,134
	rcall	binbcd
	pop	r17
	ret
	
	
	
rrd:	ldi	r20,100
	ldi	r21,0
	rcall	subdta
	mov	r29,r22

	ldi	r20,10
	ldi	r21,0
	rcall	subdta
	mov	r26,r22

	ldi	r20,1
	ldi	r21,0
	rcall	subdta
		

	mov	r17,r29
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$4
	rcall	lout1
	

	mov	r17,r26
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$5
	rcall	lout1
	
	
	ldi	r17,'.'
	ldi	r16,$6
	rcall	lout1
	
	mov	r17,r22
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$7
	rcall	lout1
	ret


disd:	push	r17
	lds	r16,103
	lds	r17,108
	rcall	bbcdn
	push	r16
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$0
	rcall	lout12
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$1
	rcall	lout12
	
	ldi	r17,'.'
	ldi	r16,$2
	rcall	lout12
		
	pop	r17
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$3
	rcall	lout12
		
	pop	r17
	ret
	

disol:	push	r17
	lds	r16,104
	lds	r17,109	
	rcall	bbcdn
	push	r16
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$40
	rcall	lout12
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$41
	rcall	lout12
	
	ldi	r17,'.'
	ldi	r16,$42
	rcall	lout12
		
	pop	r17
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$43
	rcall	lout12
	pop	r17
	ret




















; LCD INITIALIZATION
lcdint2:
	ret

	rcall	lcdo2
	rcall	lcdo2
	rcall	lcdo2
	ldi	r16,$38
	rcall	lcdo12
	ldi	r16,$e
	rcall	lcdo12
clear2:	
	ldi	r16,0
	rcall	lcdo12
	ldi	r16,0
	rcall	lcdo12
	ret

lcdo2:	ldi	r16,$30
lcdo12:	out	portb,r16
	sbi	portc,0
	rcall	dly22
	cbi	portc,0
	ret
;++++++++++++++++++++++++++++++
lout2:	ret
	out	portb,r16
	sbi	portc,0
	rcall	dly22
	rcall	dly22
	cbi	portc,0
	ret	

lout12:	ret
	ldi	r18,$80

	or	r16,r18
	out	portb,r16
	sbi	portc,0
	rcall	dly22
	cbi	portc,0
	
	mov	r16,r17
	out	portb,r16
	sbi	portc,2
	sbi	portc,0
	rcall	dly22
	cbi	portc,0
	cbi	portc,2
	ret

	
	
olcmsg:	ldi	zh,high(olc<<1)
	ldi	zl,low(olc<<1)
	rjmp	cptt
	
	
	

phmsg:	ldi	zh,high(pwrh<<1)
	ldi	zl,low(pwrh<<1)
	rjmp	cptt
	
	
	
plmsg:	ldi	zh,high(pwrl<<1)
	ldi	zl,low(pwrl<<1)
	rjmp	cptt
	
	
	
drcmsg:	ldi	zh,high(drc<<1)
	ldi	zl,low(drc<<1)
	rjmp	cptt
	
	
	
ontmsg:	ldi	zh,high(ont<<1)
	ldi	zl,low(ont<<1)
	rjmp	cptt
	
	
itdmsg: ldi	zh,high(itd<<1)
	ldi	zl,low(itd<<1)
	rjmp	cptt
	
oftmsg:	ldi	zh,high(oft<<1)
	ldi	zl,low(oft<<1)
	rjmp	cptt
	



send:	ldi	r17,8
	cbi	portd,5
	cbi	portd,6

send1:	sbi	portd,3
	sbrs	r16,7
	cbi	portd,3
	rcall	clock
	dec	r17
	cpi	r17,0
	breq	gout
	lsl	r16
	rjmp	send1
gout:	ret


clock:	sbi	portd,5
	rcall	vdly
	cbi	portd,5
	rcall	vdly
	ret
		
read:	ldi	r17,8
	ldi	r16,0
	cbi	portd,5
	cbi	portd,6
	
setd2:	sbi	portd,5
	rcall	vdly
	set
	sbis	pind,4
	clt
	bld	r16,0
	cbi	portd,5
	rcall	vdly
	dec	r17
	cpi	r17,0
	breq	gout1
	lsl	r16
	rjmp	setd2


gout1:	sts	200,r16

	ldi	r17,8
	ldi	r16,0
	cbi	portd,5
	cbi	portd,6
	
setd2y:	sbi	portd,5
	rcall	vdly
	set
	sbis	pind,4
	clt
	bld	r16,0
	cbi	portd,5
	rcall	vdly
	dec	r17
	cpi	r17,0
	breq	gout1y
	lsl	r16
	rjmp	setd2y


gout1y:	sts	201,r16
	ldi	r17,8
	ldi	r16,0
	cbi	portd,5
	cbi	portd,6
	
setd2u:	sbi	portd,5
	rcall	vdly
	set
	sbis	pind,4
	clt
	bld	r16,0
	cbi	portd,5
	rcall	vdly
	dec	r17
	cpi	r17,0
	breq	gout1u
	lsl	r16
	rjmp	setd2u

gout1u:	sts	202,r16
	sbi	portd,6
	ret

;-----------------------

binbcd:	
	ldi	r20,$64
	ldi	r21,0
	rcall	subdta
cd222:
	mov	r28,r22

cd23:
	ldi	r20,10
	ldi	r21,0
	rcall	subdta
	mov	r29,r22

	ldi	r20,1
	ldi	r21,0
	rcall	subdta
	mov	r26,r22

	ret


subdta:	ldi	r22,00
sbagn:	sub	r17,r20
	sbc	r19,r21
	brcs 	cgot
	inc	r22
	rjmp 	sbagn

cgot:	add	r17,r20
	adc 	r19,r21
	ret



disvr:	lds	r17,400
	ldi	r16,30
	add	r17,r16
	ldi	r19,0
	rcall	cd23

	mov	r17,r29
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$c
	rcall	lout1


	mov	r17,r26
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$d
	rcall	lout1

	ldi	r17,'0'
	ldi	r16,$e
	rcall	lout1
	
	ldi	r17,'V'
	ldi	r16,$f
	rcall	lout1
		
	ret





sub3:	ldi	r23,00
sbagn3:	sub	r3,r20
	sbc	r2,r21
	sbc	r1,r22
	brcs 	cgot3
	inc	r23
	rjmp 	sbagn3

cgot3:	add	r3,r20
	adc 	r2,r21
	adc	r1,r22
	ret

	
vdly:	push	r20


	ldi	r20,255
	
back422:dec	r20
	cpi	r20,0
	brne	back422	


 	ldi	r20,255
	
back443:dec	r20
	cpi	r20,0
	brne	back443	
	ldi	r20,255
	
back431: dec	r20
	cpi	r20,0
	brne	back431	
	ldi	r20,255
	
back432:dec	r20
	cpi	r20,0
	brne	back432	
	ldi	r20,255
	
back435:dec	r20
	cpi	r20,0
	brne	back435	

	pop	r20
	ret	





			
;SEND17:	MOV	R5VAL,#08
;SEND117:
;	CLR	P0.3
;	CLR	P0.4
;	SETB	P0.1
;	LCALL	DLYSEC
;	MOV	C,A.7
;	MOV	P0.1,C
;	SETB	P0.3
;	LCALL	DLYSEC
;	CLR	P0.3
;	RL	A
;;	DJNZ	R5VAL,SEND117
;	RET
		




;--------------------------------------








		
;READR:
;	MOV	MLT,#01
;	MOV	A,#00
;	MOV	R5VAL,#08
;READ19:	NOP
;	NOP
;	NOP
;	CLR	P0.3
;	LCALL	DLYSEC
;	SETB	P0.3
;	LCALL	DLYSEC
;	MOV	C,P0.2
;	RL	A	
;	MOV	A.0,C
;	CLR	P0.3
;	DJNZ	R5VAL,READ19
;	MOV	ADC_VALUE+2,A
;
;	MOV	MLT,#01
;	MOV	A,#00
;	MOV	R5VAL,#08
;READ29:	CLR	P0.3
;	LCALL	DLYSEC
;	SETB	P0.3
;	LCALL	DLYSEC
;	MOV	C,P0.2
;	RL	A
;	MOV	A.0,C
;;	CLR	P0.3
;	DJNZ	R5VAL,READ29
;	MOV	ADC_VALUE+1,A	
;	MOV	MLT,#01
;	MOV	A,#00
;	MOV	R5VAL,#08
;READ39:	CLR	P0.3
;	LCALL	DLYSEC
;	SETB	P0.3
;	LCALL	DLYSEC
;	MOV	C,P0.2
;	RL	A
;	MOV	A.0,C
;	CLR	P0.3
;	DJNZ	R5VAL,READ39
;	MOV	ADC_VALUE,A
;	SETB	P0.4
;	RET
;------------------------------------------------------

rpwr:	ldi	r16,$2
	rcall	send
	rcall	vdly
	rcall	vdly
	rcall	vdly
	rcall	read	
	lds	r17,200
	sts	303,r17
	lds	r17,201
	sts	304,r17

	rcall	dly1m

	ldi	r16,$2
	rcall	send
	rcall	vdly
	rcall	vdly
	rcall	vdly
	rcall	read	
	
	lds	r17,201
	lds	r18,304
	sub	r17,r18
	
	lds	r19,200
	lds	r18,303
	sbc	r19,r18
	brcc 	d19


	lds	r17,304
	lds	r18,201
	sub	r17,r18
	
	lds	r19,303
	lds	r18,200
	sbc	r19,r18
d19:	
	sts	300,r19
	sts	301,r17
	
	lds	r17,301
	ldi	r16,63
	mul	r16,r17
	mov	r3,r0
	mov	r2,r1
	
	lds	r17,300
	ldi	r16,63
	mul	r16,r17
	add	r2,r0
	ldi	r16,0
	adc	r1,r16
	
	ldi	r20,$a0
	ldi	r21,$86
	ldi	r22,$1
	rcall	sub3
	mov	r28,r23

	ldi	r20,$10
	ldi	r21,$27
	ldi	r22,$0
	rcall	sub3
	mov	r29,r23

	ldi	r20,$E8
	ldi	r21,$3
	ldi	r22,0
	rcall	sub3
	mov	r26,r23

	ldi	r20,$64
	ldi	r21,0
	ldi	r22,0
	rcall	sub3
	mov	r31,r23

	ldi	r20,$a
	ldi	r21,0
	ldi	r22,0
	rcall	sub3
	mov	r27,r23

	mov	r17,r28
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$45
	rcall	lout1

	mov	r17,r29
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$46
	rcall	lout1

	mov	r17,r26
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$47
	rcall	lout1

	mov	r17,r31
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$48
	rcall	lout1

	mov	r17,r27
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$49
	rcall	lout1

	ldi	r16,00
	mov	r0,r16
	mov	r1,r16
	
	
	ldi	r17,$27
	ldi	r18,$10
	mov	r16,r28
	rcall	addta
	
	ldi	r17,$3
	ldi	r18,$e8
	mov	r16,r29
	rcall	addta
	
	ldi	r17,$00
	ldi	r18,$64
	mov	r16,r26
	rcall	addta

	ldi	r17,$00
	ldi	r18,10
	mov	r16,r31
	rcall	addta

	ldi	r17,$0
	ldi	r18,$1
	mov	r16,r27
	rcall	addta

	mov	r16,r0
	sts	207,r16 ; H
	mov	r16,r1
	sts	208,r16	;L
	ret


addta:	cpi	r16,0
	brne	cadd
	ret
cadd:	add	r1,r18
	adc	r0,r17
	dec	r16
	cpi	r16,0
	brne	cadd
	ret
			



readv:	ldi	r16,$17
	rcall	send
	rcall	vdly
	rcall	vdly
	rcall	vdly
	rcall	read

	lds	r17,201
	ldi	r16,54
	mul	r16,r17
	mov	r3,r0
	mov	r2,r1
	
	lds	r17,200
	ldi	r16,54
	mul	r16,r17
	add	r2,r0
	ldi	r16,0
	adc	r1,r16

	ldi	r20,$a0
	ldi	r21,$86
	ldi	r22,$1
	rcall	sub3
	mov	r28,r23

	ldi	r20,$10
	ldi	r21,$27
	ldi	r22,0
	rcall	sub3
	mov	r29,r23

	ldi	r20,$e8
	ldi	r21,3
	ldi	r22,0
	rcall	sub3
	mov	r26,r22
	
	mov	r17,r28
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$4d
	rcall	lout1

	mov	r17,r29
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$4e
	rcall	lout1

	mov	r17,r26
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$4f
	rcall	lout1
	
	ldi	r16,10
	mul	r16,r28
	add	r0,r29
	mov	r16,r0
	sts	195,r16
	rcall	setrg
	ret

rdadc:	ldi	r16,$16	
	rcall	send

	rcall	vdly
	rcall	vdly
	rcall	vdly
	rcall	read
	lds	r17,201
	ldi	r16,34
	mul	r16,r17
	mov	r3,r0
	mov	r2,r1
	
	lds	r17,200
	ldi	r16,34
	mul	r16,r17
	add	r2,r0
	ldi	r16,0
	adc	r1,r16
	
	
	ldi	r20,$40
	ldi	r21,$42
	ldi	r22,$f
	rcall	sub3
	mov	r28,r23


	ldi	r20,$a0
	ldi	r21,$86
	ldi	r22,$1
	rcall	sub3
	mov	r29,r23

	ldi	r20,$10
	ldi	r21,$27
	ldi	r22,0
	rcall	sub3
	mov	r26,r23
	
	mov	r17,r28
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$40
	rcall	lout1

	mov	r17,r29
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$41
	rcall	lout1

	ldi	r17,'.'
	ldi	r16,$42
	rcall	lout1

	mov	r17,r26
	ldi	r18,$30
	add	r17,r18
	ldi	r16,$43
	rcall	lout1
	ldi	r16,10
	mul	r16,r29
	add	r0,r26
	mov	r29,r0
	ldi	r16,100
	mul	r16,r28
	mov	r16,r0
	add	r16,r29
	sts	133,r16
	ldi	r16,0
	adc	r16,r1
	sts	134,r16
	ret







setrg:	lds	r16,195	
	subi	r16,30
	brcc	chigh
	ldi	r16,0
	rjmp	setvv
chigh:	lds	r16,195
	subi	r16,49
	brcs	setvv0
	ldi	r16,0
	rjmp	setvv
setvv0:	lds	r16,195
	subi	r16,30


setvv:	ldi	r17,8
	mul	r16,r17	
	ldi	r16,$f4
	add	r0,r16
	ldi	r16,1
	adc	r1,r16

	mov	r26,r0
	mov	r27,r1
	ld	r16,x+
	ld	r17,x+
	sts	103,r16
	sts	108,r17

	ld	r16,x+
	ld	r17,x+
	sts	104,r16
	sts	108,r17

	ld	r16,x+
	ld	r17,x+
	sts	203,r16
	sts	204,r17

	ld	r16,x+
	ld	r17,x+
	sts	205,r16
	sts	206,r17
	ret




discl:	lds	r16,103
	push	r17
	lds	r17,108
                   
	rcall	bbcdn
	push	r16
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$2
	rcall	lout1
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$3
	rcall	lout1
	
	ldi	r17,'.'
	ldi	r16,$4
	rcall	lout1
		
	pop	r17
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$5
	rcall	lout1
	pop	r17
	ret



disch:	lds	r16,104
	push	r17
	lds	r17,109
                   
	rcall	bbcdn
	push	r16
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$7
	rcall	lout1
	
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	ldi	r16,$8
	rcall	lout1
	
	ldi	r17,'.'
	ldi	r16,$9
	rcall	lout1
		
	pop	r17
	ldi	r16,$30
	add	r17,r16
	ldi	r16,10
	rcall	lout1
	pop	r17
	ret















displs:	ldi	r16,$40
	mov	r13,r16
	lds	r16,203
	push	r17
	lds	r17,204
	rjmp	disprs

disphs:	ldi	r16,$4a
	mov	r13,r16

	lds	r16,205
	push	r17
	lds	r17,206
disprs:	push	r13
	rcall	bbcd5
	mov	r17,r27
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13
	mov	r17,r28
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13
	mov	r17,r29
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13	
	mov	r17,r30
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	inc	r13
	mov	r17,r31	
	ldi	r16,$30
	add	r17,r16
	mov	r16,r13
	rcall	lout1
	pop	r13
	pop	r17
	ret
	



setval:	rcall	displs
       	rcall	disphs
       	rcall	disch
       	rcall	discl
       	ret
       	
       	
       	
       	
  	

rdkb:	
	sbi	portc,1
	sbi	portc,2
	sbi	portc,3
	cbi	portc,0
	
	;out	portc,r16
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	
;	cbi	portd,0
	sbic	pind,4
	rjmp	cpd2
cp4:	sbis    pind,4
	rjmp	cp4
	ldi	r24,'1'
	sts	100,r24


	rjmp	kbend

cpd2:	sbic	pind,3
	rjmp	cpd3
cp5:	sbis    pind,3
	rjmp	cp5
	ldi	r24,'2'
	sts	100,r24
	rjmp	kbend

cpd3:	sbic	pind,2
	rjmp	cpd4
cp6:	sbis    pind,2
	rjmp	cp6
	ldi	r24,'3'
	sts	100,r24
	rjmp	kbend

cpd4:

	sbi	portc,0
	sbi	portc,2
	sbi	portc,3
	cbi	portc,1
	



	nop
	nop
	nop
	nop
	nop
	nop
	nop	
		
;	cbi	portd,1
	sbic	pind,4
	rjmp	cpd21
cp41:	sbis    pind,4
	rjmp	cp41
	ldi	r24,'4'
	sts	100,r24
	rjmp	kbend

cpd21:	sbic	pind,3
	rjmp	cpd31
cp51:	sbis    pind,3
	rjmp	cp51
	ldi	r24,'5'
	sts	100,r24
	rjmp	kbend

cpd31:	sbic	pind,2
	rjmp	cpd41
cp61:	sbis    pind,2
	rjmp	cp61
	ldi	r24,'6'
	sts	100,r24
	rjmp	kbend


cpd41:

	sbi	portc,1
	sbi	portc,0
	sbi	portc,3
	cbi	portc,2
	



	nop
	nop
	nop
	nop
	nop
	nop
	nop	
	
	
;	cbi	portd,2
	sbic	pind,4
	rjmp	cpd22
cp42:	sbis    pind,4
	rjmp	cp42
	ldi	r24,'7'
	sts	100,r24
	rjmp	kbend

cpd22:	sbic	pind,3
	rjmp	cpd32
cp52:	sbis    pind,3
	rjmp	cp52
	ldi	r24,'8'
	sts	100,r24
	rjmp	kbend

cpd32:	sbic	pind,2
	rjmp	cpd42
cp62:	sbis    pind,2
	rjmp	cp62
	ldi	r24,'9'
	sts	100,r24
	rjmp	kbend

cpd42:


	sbi	portc,1
	sbi	portc,2
	sbi	portc,0
	cbi	portc,3
	
	nop
	nop
	nop
	nop
	nop
	nop
	nop	
	
	
;	cbi	portd,3
	sbic	pind,4
	rjmp	cpd23
cp43:	sbis    pind,4
	rjmp	cp43
	ldi	r24,'*'
	sts	100,r24
	rjmp	kbend

cpd23:	sbic	pind,3
	rjmp	cpd33
cp53:	sbis    pind,3
	rjmp	cp53
	ldi	r24,'0'
	sts	100,r24
	rjmp	kbend

cpd33:	sbic	pind,2
	rjmp	cpd43
cp63:	sbis    pind,2
	rjmp	cp63
	ldi	r24,'#'
	sts	100,r24
kbend:	cli

	push	r20
	ldi	r20,255
	
back322:dec	r20
	cpi	r20,0
	brne	back322	
	

	ldi	r20,255
	
back332:dec	r20
	cpi	r20,0
	brne	back332	

	ldi	r20,255
	
back342:dec	r20
	cpi	r20,0
	brne	back342	
	
	
	
	ldi	r20,255
	
back522:dec	r20
	cpi	r20,0
	brne	back522	
	

	ldi	r20,255
	
back532:dec	r20
	cpi	r20,0
	brne	back532	

	ldi	r20,255
	
back542:dec	r20
	cpi	r20,0
	brne	back542	
		
	
	
	ldi	r20,255
	
back622:dec	r20
	cpi	r20,0
	brne	back622	
	

	ldi	r20,255
	
back632:dec	r20
	cpi	r20,0
	brne	back632	

	ldi	r20,255
	
back642:dec	r20
	cpi	r20,0
	brne	back642	
		
	;sei
	call	vdly
	call	vdly
	call	vdly
;	call	vdly2
;	call	vdly2
;	call	vdly2

	pop	r20

	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly

	
	
	
	rcall	dly
	rcall	dly
	push	r16
	ldi	r16,15
cpa4:	sbis    pind,4
	rjmp	cpa4
cpa5:	sbis    pind,3
	rjmp	cpa5
cpa6:	sbis    pind,2
	rjmp	cpa6
	rcall	dly
	rcall	dly
	dec	r16	
	cpi	r16,0
	brne	cpa4
	pop	r16
	cli
	ret
	
	     	
nokey:	sbi	portc,1
	sbi	portc,2
	sbi	portc,0
	sbi	portc,3	       	
       	
       	rcall	dly105
       	
       	ret
       	
      	

cpd43:	ldi	r17,$ff
	sts	100,r17
	ret






	rjmp	rdkb
	
 	
       	
       	;portc.4    sda
       	;portc,5    clk
       	
       	
sndi2c:	sbrs    r16,7
	rjmp	cdl1
	sbi	portc,4
	rjmp	cb6
cdl1:	cbi	portc,4
cb6:	rcall	clk

	sbrs    r16,6
	rjmp	cdl2
	sbi	portc,4
	rjmp	cb62
cdl2:	cbi	portc,4
cb62:	rcall	clk
    	
  	sbrs    r16,5
	rjmp	cdl3
	sbi	portc,4
	rjmp	cb63
cdl3:	cbi	portc,4
cb63:	rcall	clk	

	sbrs    r16,4
	rjmp	cdl4
	sbi	portc,4
	rjmp	cb64
cdl4:	cbi	portc,4
cb64:	rcall	clk


	sbrs    r16,3
	rjmp	cdl5
	sbi	portc,4
	rjmp	cb65
cdl5:	cbi	portc,4
cb65:	rcall	clk
	
	
	sbrs    r16,2
	rjmp	cdl6
	sbi	portc,4
	rjmp	cb66
cdl6:	cbi	portc,4
cb66:	rcall	clk

	sbrs    r16,1
	rjmp	cdl7
	sbi	portc,4
	rjmp	cb67
cdl7:	cbi	portc,4
cb67:	rcall	clk

	sbrs    r16,0
	rjmp	cdl8
	sbi	portc,4
	rjmp	cb68
cdl8:	cbi	portc,4
cb68:	rcall	clk
	rcall	dly
	rcall	dly
	rcall	dly
	rcall	dly
	
;	sbi	portc,4
;	sbi	portc,5
;wack:	sbis	rack
;	rjmp	wack
;wack1:	sbic  ackrr
;	rjmp	wack1
	ret	
	


start:	cbi	portc,5
	sbi	portc,4
	sbi	portc,5

	rcall	dly

	cbi	portc,4
	rcall	dly
	nop
	nop
	ret
	
	
	
stop:	cbi	portc,5
	cbi	portc,4
	nop
	nop
	nop
	sbi	portc,5
	nop
	nop
	nop
	sbi	portc,4
	ret
	








clk:	sbi	portc,5
	rcall	dly
	cbi	portc,5
	rcall	dly
	ret







			
;----------------------------------------
.cseg

table:	 	
;	.DB	$03F ;0
;	.DB	$006  ;1
;	.DB	$0DB ;2
;	.DB	$CF  ;3
;	.DB	$E6 ;4
;	.DB	$ED  ;5
;	.DB	$FD  ;6
;	.DB	$07   ;7
;	.DB	$7F  ;8
;	.DB	$6F  ;9
;	.DB	$77  ;10
;	.DB	00 ;$7c  ;11
;	.DB	00 ;$39  ;12
;	.DB	00 ;$57  ;13
;	.DB	00 ;$79  ;14
;	.DB	0 ;;$00 ;15
;	.DB	000  ;16
;	.DB	00  ;17
;	.DB 	$9E  ;18
;;	.DB	$2A  ;19
;;	.DB	$7A  ;20
;	.DB	$73  ;21 ;		;21 ;P
;	.DB     $54   ;22 ;n
;	.DB	$71 ; 23  ;F
;	.DB	$5e; 24	;d
;	.DB	$50   ;25  ;r
;	.DB	$38	;26  L
	
dmm1:	
	.DB	"MSG NO 1 MSG  NO" 
	
dmm2:
	.DB	" PLEASE WAIT. . "

clrm:	
	.DB	"                "
	
olc:	
	.DB	"Over Curr       " 
	
drc:
	.DB	"DryRun Cur      "

	
ont:	
	.DB	"On Time         " 
	
oft:
	.DB	"Off Time    . . "

pwrh:
	.DB     "Pwrh            "
	
pwrl:
	.DB	"Pwrl            "
	
	
msg11:
	.DB	"   Digi-Tech    "
	
msg12:
	.DB	"   Bangalore    "
	
msg13:	
	.DB	"Token:N/A       "

msg14:	
	.DB	"Pen:0          x"
	


msg15:	
	.DB	"  Tokens End    "
	
itd:
	.DB	"Pipe delay      "
	


		