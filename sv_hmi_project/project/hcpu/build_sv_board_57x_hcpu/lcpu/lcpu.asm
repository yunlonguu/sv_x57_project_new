
build_sv_board_57x_hcpu\lcpu\lcpu.elf:     file format elf32-littlearm


Disassembly of section .text:

00400000 <__Vectors>:
  400000:	20403650 	.word	0x20403650
  400004:	0040038d 	.word	0x0040038d
  400008:	0040042d 	.word	0x0040042d
  40000c:	004025e1 	.word	0x004025e1
  400010:	0040261f 	.word	0x0040261f
  400014:	004003d7 	.word	0x004003d7
  400018:	004003d7 	.word	0x004003d7
  40001c:	004003d7 	.word	0x004003d7
	...
  40002c:	004003d7 	.word	0x004003d7
  400030:	004003d7 	.word	0x004003d7
  400034:	00000000 	.word	0x00000000
  400038:	00402541 	.word	0x00402541
  40003c:	00400849 	.word	0x00400849
  400040:	004003d7 	.word	0x004003d7
  400044:	004003d7 	.word	0x004003d7
  400048:	004003d7 	.word	0x004003d7
  40004c:	004003d7 	.word	0x004003d7
  400050:	004003d7 	.word	0x004003d7
  400054:	004003d7 	.word	0x004003d7
  400058:	004003d7 	.word	0x004003d7
  40005c:	004003d7 	.word	0x004003d7
  400060:	004003d7 	.word	0x004003d7
  400064:	004003d7 	.word	0x004003d7
  400068:	004003d7 	.word	0x004003d7
  40006c:	004003d7 	.word	0x004003d7
  400070:	004003d7 	.word	0x004003d7
  400074:	004003d7 	.word	0x004003d7
  400078:	004003d7 	.word	0x004003d7
  40007c:	004003d7 	.word	0x004003d7
  400080:	004003d7 	.word	0x004003d7
  400084:	004003d7 	.word	0x004003d7
  400088:	004003d7 	.word	0x004003d7
  40008c:	004003d7 	.word	0x004003d7
  400090:	004003d7 	.word	0x004003d7
  400094:	004003d7 	.word	0x004003d7
  400098:	004003d7 	.word	0x004003d7
  40009c:	00400751 	.word	0x00400751
  4000a0:	004003d7 	.word	0x004003d7
  4000a4:	004003d7 	.word	0x004003d7
  4000a8:	004003d7 	.word	0x004003d7
  4000ac:	004003d7 	.word	0x004003d7
  4000b0:	004003d7 	.word	0x004003d7
  4000b4:	004003d7 	.word	0x004003d7
  4000b8:	004003d7 	.word	0x004003d7
  4000bc:	004003d7 	.word	0x004003d7
	...

00400100 <deregister_tm_clones>:
  400100:	4803      	ldr	r0, [pc, #12]	@ (400110 <deregister_tm_clones+0x10>)
  400102:	4b04      	ldr	r3, [pc, #16]	@ (400114 <deregister_tm_clones+0x14>)
  400104:	4283      	cmp	r3, r0
  400106:	d002      	beq.n	40010e <deregister_tm_clones+0xe>
  400108:	4b03      	ldr	r3, [pc, #12]	@ (400118 <deregister_tm_clones+0x18>)
  40010a:	b103      	cbz	r3, 40010e <deregister_tm_clones+0xe>
  40010c:	4718      	bx	r3
  40010e:	4770      	bx	lr
  400110:	20403250 	.word	0x20403250
  400114:	20403250 	.word	0x20403250
  400118:	00000000 	.word	0x00000000

0040011c <register_tm_clones>:
  40011c:	4b06      	ldr	r3, [pc, #24]	@ (400138 <register_tm_clones+0x1c>)
  40011e:	4907      	ldr	r1, [pc, #28]	@ (40013c <register_tm_clones+0x20>)
  400120:	1ac9      	subs	r1, r1, r3
  400122:	1089      	asrs	r1, r1, #2
  400124:	bf48      	it	mi
  400126:	3101      	addmi	r1, #1
  400128:	1049      	asrs	r1, r1, #1
  40012a:	d003      	beq.n	400134 <register_tm_clones+0x18>
  40012c:	4b04      	ldr	r3, [pc, #16]	@ (400140 <register_tm_clones+0x24>)
  40012e:	b10b      	cbz	r3, 400134 <register_tm_clones+0x18>
  400130:	4801      	ldr	r0, [pc, #4]	@ (400138 <register_tm_clones+0x1c>)
  400132:	4718      	bx	r3
  400134:	4770      	bx	lr
  400136:	bf00      	nop
  400138:	20403250 	.word	0x20403250
  40013c:	20403250 	.word	0x20403250
  400140:	00000000 	.word	0x00000000

00400144 <__do_global_dtors_aux>:
  400144:	b510      	push	{r4, lr}
  400146:	4c06      	ldr	r4, [pc, #24]	@ (400160 <__do_global_dtors_aux+0x1c>)
  400148:	7823      	ldrb	r3, [r4, #0]
  40014a:	b943      	cbnz	r3, 40015e <__do_global_dtors_aux+0x1a>
  40014c:	f7ff ffd8 	bl	400100 <deregister_tm_clones>
  400150:	4b04      	ldr	r3, [pc, #16]	@ (400164 <__do_global_dtors_aux+0x20>)
  400152:	b113      	cbz	r3, 40015a <__do_global_dtors_aux+0x16>
  400154:	4804      	ldr	r0, [pc, #16]	@ (400168 <__do_global_dtors_aux+0x24>)
  400156:	f3af 8000 	nop.w
  40015a:	2301      	movs	r3, #1
  40015c:	7023      	strb	r3, [r4, #0]
  40015e:	bd10      	pop	{r4, pc}
  400160:	20403650 	.word	0x20403650
  400164:	00000000 	.word	0x00000000
  400168:	00403140 	.word	0x00403140

0040016c <frame_dummy>:
  40016c:	b508      	push	{r3, lr}
  40016e:	4b05      	ldr	r3, [pc, #20]	@ (400184 <frame_dummy+0x18>)
  400170:	b11b      	cbz	r3, 40017a <frame_dummy+0xe>
  400172:	4905      	ldr	r1, [pc, #20]	@ (400188 <frame_dummy+0x1c>)
  400174:	4805      	ldr	r0, [pc, #20]	@ (40018c <frame_dummy+0x20>)
  400176:	f3af 8000 	nop.w
  40017a:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  40017e:	f7ff bfcd 	b.w	40011c <register_tm_clones>
  400182:	bf00      	nop
  400184:	00000000 	.word	0x00000000
  400188:	20403654 	.word	0x20403654
  40018c:	00403140 	.word	0x00403140

00400190 <SystemClock_Config>:
  400190:	4770      	bx	lr

00400192 <main>:
  400192:	b508      	push	{r3, lr}
  400194:	f000 f808 	bl	4001a8 <sv_app_init>
  400198:	2000      	movs	r0, #0
  40019a:	bd08      	pop	{r3, pc}

0040019c <sv_app_thread_entry>:
  40019c:	b508      	push	{r3, lr}
  40019e:	f44f 707a 	mov.w	r0, #1000	@ 0x3e8
  4001a2:	f001 fd24 	bl	401bee <rt_thread_mdelay>
  4001a6:	e7fa      	b.n	40019e <sv_app_thread_entry+0x2>

004001a8 <sv_app_init>:
  4001a8:	b513      	push	{r0, r1, r4, lr}
  4001aa:	4c0f      	ldr	r4, [pc, #60]	@ (4001e8 <sv_app_init+0x40>)
  4001ac:	6822      	ldr	r2, [r4, #0]
  4001ae:	b9c2      	cbnz	r2, 4001e2 <sv_app_init+0x3a>
  4001b0:	2319      	movs	r3, #25
  4001b2:	2114      	movs	r1, #20
  4001b4:	480d      	ldr	r0, [pc, #52]	@ (4001ec <sv_app_init+0x44>)
  4001b6:	e9cd 3100 	strd	r3, r1, [sp]
  4001ba:	f44f 5380 	mov.w	r3, #4096	@ 0x1000
  4001be:	490c      	ldr	r1, [pc, #48]	@ (4001f0 <sv_app_init+0x48>)
  4001c0:	f001 fe38 	bl	401e34 <rt_thread_create>
  4001c4:	6020      	str	r0, [r4, #0]
  4001c6:	b938      	cbnz	r0, 4001d8 <sv_app_init+0x30>
  4001c8:	224e      	movs	r2, #78	@ 0x4e
  4001ca:	490a      	ldr	r1, [pc, #40]	@ (4001f4 <sv_app_init+0x4c>)
  4001cc:	480a      	ldr	r0, [pc, #40]	@ (4001f8 <sv_app_init+0x50>)
  4001ce:	b002      	add	sp, #8
  4001d0:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4001d4:	f000 be64 	b.w	400ea0 <rt_assert_handler>
  4001d8:	b002      	add	sp, #8
  4001da:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4001de:	f001 bd51 	b.w	401c84 <rt_thread_startup>
  4001e2:	b002      	add	sp, #8
  4001e4:	bd10      	pop	{r4, pc}
  4001e6:	bf00      	nop
  4001e8:	2040366c 	.word	0x2040366c
  4001ec:	004027a8 	.word	0x004027a8
  4001f0:	0040019d 	.word	0x0040019d
  4001f4:	00402d59 	.word	0x00402d59
  4001f8:	00402a35 	.word	0x00402a35

004001fc <HAL_PreInit>:
  4001fc:	b508      	push	{r3, lr}
  4001fe:	f000 f997 	bl	400530 <HAL_LPAON_EnableXT48>
  400202:	f04f 4280 	mov.w	r2, #1073741824	@ 0x40000000
  400206:	6913      	ldr	r3, [r2, #16]
  400208:	2101      	movs	r1, #1
  40020a:	f023 0303 	bic.w	r3, r3, #3
  40020e:	f043 0301 	orr.w	r3, r3, #1
  400212:	6113      	str	r3, [r2, #16]
  400214:	6913      	ldr	r3, [r2, #16]
  400216:	2002      	movs	r0, #2
  400218:	f043 0310 	orr.w	r3, r3, #16
  40021c:	6113      	str	r3, [r2, #16]
  40021e:	2203      	movs	r2, #3
  400220:	f000 f9f0 	bl	400604 <HAL_RCC_LCPU_SetDiv>
  400224:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  400228:	f002 bf5c 	b.w	4030e4 <HAL_MspInit>

0040022c <BSP_IO_Init>:
  40022c:	b508      	push	{r3, lr}
  40022e:	f000 f805 	bl	40023c <BSP_PIN_Init>
  400232:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  400236:	2001      	movs	r0, #1
  400238:	f000 b802 	b.w	400240 <BSP_Power_Up>

0040023c <BSP_PIN_Init>:
  40023c:	4770      	bx	lr

0040023e <BSP_PowerUpCustom>:
  40023e:	4770      	bx	lr

00400240 <BSP_Power_Up>:
  400240:	b508      	push	{r3, lr}
  400242:	f7ff fffc 	bl	40023e <BSP_PowerUpCustom>
  400246:	bd08      	pop	{r3, pc}

00400248 <hw_preinit0>:
  400248:	4770      	bx	lr
	...

0040024c <mpu_config>:
  40024c:	f3bf 8f5f 	dmb	sy
  400250:	4b33      	ldr	r3, [pc, #204]	@ (400320 <mpu_config+0xd4>)
  400252:	6a5a      	ldr	r2, [r3, #36]	@ 0x24
  400254:	f422 3280 	bic.w	r2, r2, #65536	@ 0x10000
  400258:	625a      	str	r2, [r3, #36]	@ 0x24
  40025a:	f8d3 2094 	ldr.w	r2, [r3, #148]	@ 0x94
  40025e:	f022 0201 	bic.w	r2, r2, #1
  400262:	f8c3 2094 	str.w	r2, [r3, #148]	@ 0x94
  400266:	f3bf 8f4f 	dsb	sy
  40026a:	f3bf 8f6f 	isb	sy
  40026e:	2200      	movs	r2, #0
  400270:	4611      	mov	r1, r2
  400272:	f8c3 2098 	str.w	r2, [r3, #152]	@ 0x98
  400276:	3201      	adds	r2, #1
  400278:	2a08      	cmp	r2, #8
  40027a:	f8c3 10a0 	str.w	r1, [r3, #160]	@ 0xa0
  40027e:	d1f8      	bne.n	400272 <mpu_config+0x26>
  400280:	f8d3 20c0 	ldr.w	r2, [r3, #192]	@ 0xc0
  400284:	f022 02ff 	bic.w	r2, r2, #255	@ 0xff
  400288:	f042 0222 	orr.w	r2, r2, #34	@ 0x22
  40028c:	f8c3 20c0 	str.w	r2, [r3, #192]	@ 0xc0
  400290:	f8d3 20c0 	ldr.w	r2, [r3, #192]	@ 0xc0
  400294:	f422 427f 	bic.w	r2, r2, #65280	@ 0xff00
  400298:	f442 4288 	orr.w	r2, r2, #17408	@ 0x4400
  40029c:	f8c3 20c0 	str.w	r2, [r3, #192]	@ 0xc0
  4002a0:	f8d3 20c0 	ldr.w	r2, [r3, #192]	@ 0xc0
  4002a4:	f422 027f 	bic.w	r2, r2, #16711680	@ 0xff0000
  4002a8:	f8c3 20c0 	str.w	r2, [r3, #192]	@ 0xc0
  4002ac:	2206      	movs	r2, #6
  4002ae:	f8c3 1098 	str.w	r1, [r3, #152]	@ 0x98
  4002b2:	f8c3 209c 	str.w	r2, [r3, #156]	@ 0x9c
  4002b6:	4a1b      	ldr	r2, [pc, #108]	@ (400324 <mpu_config+0xd8>)
  4002b8:	491b      	ldr	r1, [pc, #108]	@ (400328 <mpu_config+0xdc>)
  4002ba:	f8c3 20a0 	str.w	r2, [r3, #160]	@ 0xa0
  4002be:	2201      	movs	r2, #1
  4002c0:	f8c3 2098 	str.w	r2, [r3, #152]	@ 0x98
  4002c4:	4a19      	ldr	r2, [pc, #100]	@ (40032c <mpu_config+0xe0>)
  4002c6:	f8c3 209c 	str.w	r2, [r3, #156]	@ 0x9c
  4002ca:	4a19      	ldr	r2, [pc, #100]	@ (400330 <mpu_config+0xe4>)
  4002cc:	f8c3 20a0 	str.w	r2, [r3, #160]	@ 0xa0
  4002d0:	2202      	movs	r2, #2
  4002d2:	f8c3 2098 	str.w	r2, [r3, #152]	@ 0x98
  4002d6:	f102 5228 	add.w	r2, r2, #704643072	@ 0x2a000000
  4002da:	f8c3 209c 	str.w	r2, [r3, #156]	@ 0x9c
  4002de:	4a15      	ldr	r2, [pc, #84]	@ (400334 <mpu_config+0xe8>)
  4002e0:	f8c3 20a0 	str.w	r2, [r3, #160]	@ 0xa0
  4002e4:	2203      	movs	r2, #3
  4002e6:	f8c3 2098 	str.w	r2, [r3, #152]	@ 0x98
  4002ea:	f8c3 109c 	str.w	r1, [r3, #156]	@ 0x9c
  4002ee:	4912      	ldr	r1, [pc, #72]	@ (400338 <mpu_config+0xec>)
  4002f0:	f8c3 10a0 	str.w	r1, [r3, #160]	@ 0xa0
  4002f4:	2104      	movs	r1, #4
  4002f6:	f8c3 1098 	str.w	r1, [r3, #152]	@ 0x98
  4002fa:	4910      	ldr	r1, [pc, #64]	@ (40033c <mpu_config+0xf0>)
  4002fc:	f8c3 109c 	str.w	r1, [r3, #156]	@ 0x9c
  400300:	490f      	ldr	r1, [pc, #60]	@ (400340 <mpu_config+0xf4>)
  400302:	f8c3 10a0 	str.w	r1, [r3, #160]	@ 0xa0
  400306:	f3bf 8f5f 	dmb	sy
  40030a:	f8c3 2094 	str.w	r2, [r3, #148]	@ 0x94
  40030e:	6a5a      	ldr	r2, [r3, #36]	@ 0x24
  400310:	f442 3280 	orr.w	r2, r2, #65536	@ 0x10000
  400314:	625a      	str	r2, [r3, #36]	@ 0x24
  400316:	f3bf 8f4f 	dsb	sy
  40031a:	f3bf 8f6f 	isb	sy
  40031e:	4770      	bx	lr
  400320:	e000ed00 	.word	0xe000ed00
  400324:	004bffe1 	.word	0x004bffe1
  400328:	40000003 	.word	0x40000003
  40032c:	60000002 	.word	0x60000002
  400330:	9fffffe3 	.word	0x9fffffe3
  400334:	2a27ffe3 	.word	0x2a27ffe3
  400338:	5fffffe5 	.word	0x5fffffe5
  40033c:	203fc002 	.word	0x203fc002
  400340:	204fffe3 	.word	0x204fffe3

00400344 <cache_enable>:
  400344:	4770      	bx	lr

00400346 <cache_disable>:
  400346:	4770      	bx	lr

00400348 <SystemPowerOnModeInit>:
  400348:	4770      	bx	lr
	...

0040034c <SystemInit>:
  40034c:	b508      	push	{r3, lr}
  40034e:	4a0b      	ldr	r2, [pc, #44]	@ (40037c <SystemInit+0x30>)
  400350:	4b0b      	ldr	r3, [pc, #44]	@ (400380 <SystemInit+0x34>)
  400352:	609a      	str	r2, [r3, #8]
  400354:	f8d3 2088 	ldr.w	r2, [r3, #136]	@ 0x88
  400358:	f042 023f 	orr.w	r2, r2, #63	@ 0x3f
  40035c:	f8c3 2088 	str.w	r2, [r3, #136]	@ 0x88
  400360:	f7ff ff72 	bl	400248 <hw_preinit0>
  400364:	f7ff ffef 	bl	400346 <cache_disable>
  400368:	f7ff ff70 	bl	40024c <mpu_config>
  40036c:	f7ff ffea 	bl	400344 <cache_enable>
  400370:	f7ff ffea 	bl	400348 <SystemPowerOnModeInit>
  400374:	4b03      	ldr	r3, [pc, #12]	@ (400384 <SystemInit+0x38>)
  400376:	4a04      	ldr	r2, [pc, #16]	@ (400388 <SystemInit+0x3c>)
  400378:	601a      	str	r2, [r3, #0]
  40037a:	bd08      	pop	{r3, pc}
  40037c:	00400000 	.word	0x00400000
  400380:	e000ed00 	.word	0xe000ed00
  400384:	2040315c 	.word	0x2040315c
  400388:	017d7840 	.word	0x017d7840

0040038c <Reset_Handler>:
  40038c:	f8df d048 	ldr.w	sp, [pc, #72]	@ 4003d8 <ACPU2LCPU_IRQHandler+0x2>
  400390:	4812      	ldr	r0, [pc, #72]	@ (4003dc <ACPU2LCPU_IRQHandler+0x6>)
  400392:	f380 880a 	msr	MSPLIM, r0
  400396:	f7ff ffd9 	bl	40034c <SystemInit>
  40039a:	4c11      	ldr	r4, [pc, #68]	@ (4003e0 <ACPU2LCPU_IRQHandler+0xa>)
  40039c:	4d11      	ldr	r5, [pc, #68]	@ (4003e4 <ACPU2LCPU_IRQHandler+0xe>)
  40039e:	42ac      	cmp	r4, r5
  4003a0:	da09      	bge.n	4003b6 <Reset_Handler+0x2a>
  4003a2:	6821      	ldr	r1, [r4, #0]
  4003a4:	6862      	ldr	r2, [r4, #4]
  4003a6:	68a3      	ldr	r3, [r4, #8]
  4003a8:	3b04      	subs	r3, #4
  4003aa:	bfa2      	ittt	ge
  4003ac:	58c8      	ldrge	r0, [r1, r3]
  4003ae:	50d0      	strge	r0, [r2, r3]
  4003b0:	e7fa      	bge.n	4003a8 <Reset_Handler+0x1c>
  4003b2:	340c      	adds	r4, #12
  4003b4:	e7f3      	b.n	40039e <Reset_Handler+0x12>
  4003b6:	4b0c      	ldr	r3, [pc, #48]	@ (4003e8 <ACPU2LCPU_IRQHandler+0x12>)
  4003b8:	4c0c      	ldr	r4, [pc, #48]	@ (4003ec <ACPU2LCPU_IRQHandler+0x16>)
  4003ba:	42a3      	cmp	r3, r4
  4003bc:	da08      	bge.n	4003d0 <Reset_Handler+0x44>
  4003be:	6819      	ldr	r1, [r3, #0]
  4003c0:	685a      	ldr	r2, [r3, #4]
  4003c2:	2000      	movs	r0, #0
  4003c4:	3a04      	subs	r2, #4
  4003c6:	bfa4      	itt	ge
  4003c8:	5088      	strge	r0, [r1, r2]
  4003ca:	e7fb      	bge.n	4003c4 <Reset_Handler+0x38>
  4003cc:	3308      	adds	r3, #8
  4003ce:	e7f4      	b.n	4003ba <Reset_Handler+0x2e>
  4003d0:	f000 fb05 	bl	4009de <entry>
  4003d4:	e7fe      	b.n	4003d4 <Reset_Handler+0x48>

004003d6 <ACPU2LCPU_IRQHandler>:
  4003d6:	e7fe      	b.n	4003d6 <ACPU2LCPU_IRQHandler>
  4003d8:	20403650 	.word	0x20403650
  4003dc:	20403250 	.word	0x20403250
  4003e0:	00403154 	.word	0x00403154
  4003e4:	00403154 	.word	0x00403154
  4003e8:	00403154 	.word	0x00403154
  4003ec:	0040315c 	.word	0x0040315c

004003f0 <__aeabi_unwind_cpp_pr0>:
  4003f0:	2000      	movs	r0, #0
  4003f2:	4770      	bx	lr

004003f4 <HAL_PostMspInit>:
  4003f4:	4770      	bx	lr

004003f6 <HAL_Init>:
  4003f6:	b508      	push	{r3, lr}
  4003f8:	f7ff ff00 	bl	4001fc <HAL_PreInit>
  4003fc:	f7ff fffa 	bl	4003f4 <HAL_PostMspInit>
  400400:	f000 f931 	bl	400666 <HAL_RCC_Init>
  400404:	2003      	movs	r0, #3
  400406:	f000 f81f 	bl	400448 <HAL_NVIC_SetPriorityGrouping>
  40040a:	2000      	movs	r0, #0
  40040c:	f000 fa2c 	bl	400868 <HAL_InitTick>
  400410:	3800      	subs	r0, #0
  400412:	bf18      	it	ne
  400414:	2001      	movne	r0, #1
  400416:	bd08      	pop	{r3, pc}

00400418 <HAL_IncTick>:
  400418:	4a02      	ldr	r2, [pc, #8]	@ (400424 <HAL_IncTick+0xc>)
  40041a:	6813      	ldr	r3, [r2, #0]
  40041c:	3301      	adds	r3, #1
  40041e:	6013      	str	r3, [r2, #0]
  400420:	4770      	bx	lr
  400422:	bf00      	nop
  400424:	20403670 	.word	0x20403670

00400428 <WDT_IRQHandler>:
  400428:	4770      	bx	lr
	...

0040042c <NMI_Handler>:
  40042c:	b508      	push	{r3, lr}
  40042e:	4b05      	ldr	r3, [pc, #20]	@ (400444 <NMI_Handler+0x18>)
  400430:	689b      	ldr	r3, [r3, #8]
  400432:	005b      	lsls	r3, r3, #1
  400434:	d502      	bpl.n	40043c <NMI_Handler+0x10>
  400436:	f000 f9cb 	bl	4007d0 <DBG_Trigger_IRQHandler>
  40043a:	bd08      	pop	{r3, pc}
  40043c:	f7ff fff4 	bl	400428 <WDT_IRQHandler>
  400440:	e7fb      	b.n	40043a <NMI_Handler+0xe>
  400442:	bf00      	nop
  400444:	4000f000 	.word	0x4000f000

00400448 <HAL_NVIC_SetPriorityGrouping>:
  400448:	1ec3      	subs	r3, r0, #3
  40044a:	2b04      	cmp	r3, #4
  40044c:	d900      	bls.n	400450 <HAL_NVIC_SetPriorityGrouping+0x8>
  40044e:	e7fe      	b.n	40044e <HAL_NVIC_SetPriorityGrouping+0x6>
  400450:	4a06      	ldr	r2, [pc, #24]	@ (40046c <HAL_NVIC_SetPriorityGrouping+0x24>)
  400452:	68d3      	ldr	r3, [r2, #12]
  400454:	f423 63e0 	bic.w	r3, r3, #1792	@ 0x700
  400458:	041b      	lsls	r3, r3, #16
  40045a:	0c1b      	lsrs	r3, r3, #16
  40045c:	ea43 2000 	orr.w	r0, r3, r0, lsl #8
  400460:	f040 60bf 	orr.w	r0, r0, #100139008	@ 0x5f80000
  400464:	f440 3000 	orr.w	r0, r0, #131072	@ 0x20000
  400468:	60d0      	str	r0, [r2, #12]
  40046a:	4770      	bx	lr
  40046c:	e000ed00 	.word	0xe000ed00

00400470 <HAL_NVIC_SetPriority>:
  400470:	2a0f      	cmp	r2, #15
  400472:	b530      	push	{r4, r5, lr}
  400474:	d900      	bls.n	400478 <HAL_NVIC_SetPriority+0x8>
  400476:	e7fe      	b.n	400476 <HAL_NVIC_SetPriority+0x6>
  400478:	290f      	cmp	r1, #15
  40047a:	d900      	bls.n	40047e <HAL_NVIC_SetPriority+0xe>
  40047c:	e7fe      	b.n	40047c <HAL_NVIC_SetPriority+0xc>
  40047e:	4b15      	ldr	r3, [pc, #84]	@ (4004d4 <HAL_NVIC_SetPriority+0x64>)
  400480:	68dc      	ldr	r4, [r3, #12]
  400482:	f3c4 2402 	ubfx	r4, r4, #8, #3
  400486:	f1c4 0307 	rsb	r3, r4, #7
  40048a:	1ce5      	adds	r5, r4, #3
  40048c:	2b03      	cmp	r3, #3
  40048e:	bf28      	it	cs
  400490:	2303      	movcs	r3, #3
  400492:	2d06      	cmp	r5, #6
  400494:	f04f 35ff 	mov.w	r5, #4294967295
  400498:	bf94      	ite	ls
  40049a:	2400      	movls	r4, #0
  40049c:	3c04      	subhi	r4, #4
  40049e:	fa05 f303 	lsl.w	r3, r5, r3
  4004a2:	ea21 0303 	bic.w	r3, r1, r3
  4004a6:	40a5      	lsls	r5, r4
  4004a8:	ea22 0205 	bic.w	r2, r2, r5
  4004ac:	40a3      	lsls	r3, r4
  4004ae:	2800      	cmp	r0, #0
  4004b0:	ea43 0302 	orr.w	r3, r3, r2
  4004b4:	bfac      	ite	ge
  4004b6:	f100 4060 	addge.w	r0, r0, #3758096384	@ 0xe0000000
  4004ba:	4a07      	ldrlt	r2, [pc, #28]	@ (4004d8 <HAL_NVIC_SetPriority+0x68>)
  4004bc:	ea4f 1343 	mov.w	r3, r3, lsl #5
  4004c0:	b2db      	uxtb	r3, r3
  4004c2:	bfab      	itete	ge
  4004c4:	f500 4061 	addge.w	r0, r0, #57600	@ 0xe100
  4004c8:	f000 000f 	andlt.w	r0, r0, #15
  4004cc:	f880 3300 	strbge.w	r3, [r0, #768]	@ 0x300
  4004d0:	5413      	strblt	r3, [r2, r0]
  4004d2:	bd30      	pop	{r4, r5, pc}
  4004d4:	e000ed00 	.word	0xe000ed00
  4004d8:	e000ed14 	.word	0xe000ed14

004004dc <HAL_SYSTICK_CLKSourceConfig>:
  4004dc:	2804      	cmp	r0, #4
  4004de:	d001      	beq.n	4004e4 <HAL_SYSTICK_CLKSourceConfig+0x8>
  4004e0:	b138      	cbz	r0, 4004f2 <HAL_SYSTICK_CLKSourceConfig+0x16>
  4004e2:	e7fe      	b.n	4004e2 <HAL_SYSTICK_CLKSourceConfig+0x6>
  4004e4:	f04f 22e0 	mov.w	r2, #3758153728	@ 0xe000e000
  4004e8:	6913      	ldr	r3, [r2, #16]
  4004ea:	f043 0304 	orr.w	r3, r3, #4
  4004ee:	6113      	str	r3, [r2, #16]
  4004f0:	4770      	bx	lr
  4004f2:	f04f 22e0 	mov.w	r2, #3758153728	@ 0xe000e000
  4004f6:	6913      	ldr	r3, [r2, #16]
  4004f8:	f023 0304 	bic.w	r3, r3, #4
  4004fc:	e7f7      	b.n	4004ee <HAL_SYSTICK_CLKSourceConfig+0x12>
	...

00400500 <HAL_LCPU_ASSERT_INFO_set>:
  400500:	f04f 32a5 	mov.w	r2, #2779096485	@ 0xa5a5a5a5
  400504:	4b01      	ldr	r3, [pc, #4]	@ (40050c <HAL_LCPU_ASSERT_INFO_set+0xc>)
  400506:	f8c3 2dbc 	str.w	r2, [r3, #3516]	@ 0xdbc
  40050a:	4770      	bx	lr
  40050c:	2040f000 	.word	0x2040f000

00400510 <HAL_LPAON_WakeCore>:
  400510:	2801      	cmp	r0, #1
  400512:	d109      	bne.n	400528 <HAL_LPAON_WakeCore+0x18>
  400514:	4b05      	ldr	r3, [pc, #20]	@ (40052c <HAL_LPAON_WakeCore+0x1c>)
  400516:	6a5a      	ldr	r2, [r3, #36]	@ 0x24
  400518:	f042 0201 	orr.w	r2, r2, #1
  40051c:	625a      	str	r2, [r3, #36]	@ 0x24
  40051e:	6a5a      	ldr	r2, [r3, #36]	@ 0x24
  400520:	0692      	lsls	r2, r2, #26
  400522:	d5fc      	bpl.n	40051e <HAL_LPAON_WakeCore+0xe>
  400524:	2000      	movs	r0, #0
  400526:	4770      	bx	lr
  400528:	2001      	movs	r0, #1
  40052a:	4770      	bx	lr
  40052c:	40040000 	.word	0x40040000

00400530 <HAL_LPAON_EnableXT48>:
  400530:	4b04      	ldr	r3, [pc, #16]	@ (400544 <HAL_LPAON_EnableXT48+0x14>)
  400532:	689a      	ldr	r2, [r3, #8]
  400534:	f042 0202 	orr.w	r2, r2, #2
  400538:	609a      	str	r2, [r3, #8]
  40053a:	689a      	ldr	r2, [r3, #8]
  40053c:	2a00      	cmp	r2, #0
  40053e:	dafc      	bge.n	40053a <HAL_LPAON_EnableXT48+0xa>
  400540:	4770      	bx	lr
  400542:	bf00      	nop
  400544:	40040000 	.word	0x40040000

00400548 <HAL_MAILBOX_IRQHandler>:
  400548:	b570      	push	{r4, r5, r6, lr}
  40054a:	4605      	mov	r5, r0
  40054c:	2600      	movs	r6, #0
  40054e:	6803      	ldr	r3, [r0, #0]
  400550:	691c      	ldr	r4, [r3, #16]
  400552:	609c      	str	r4, [r3, #8]
  400554:	b904      	cbnz	r4, 400558 <HAL_MAILBOX_IRQHandler+0x10>
  400556:	bd70      	pop	{r4, r5, r6, pc}
  400558:	07e3      	lsls	r3, r4, #31
  40055a:	d504      	bpl.n	400566 <HAL_MAILBOX_IRQHandler+0x1e>
  40055c:	68ab      	ldr	r3, [r5, #8]
  40055e:	b113      	cbz	r3, 400566 <HAL_MAILBOX_IRQHandler+0x1e>
  400560:	4628      	mov	r0, r5
  400562:	b2f1      	uxtb	r1, r6
  400564:	4798      	blx	r3
  400566:	0864      	lsrs	r4, r4, #1
  400568:	3601      	adds	r6, #1
  40056a:	e7f3      	b.n	400554 <HAL_MAILBOX_IRQHandler+0xc>

0040056c <HAL_RCC_HCPU_GetDLLFreq>:
  40056c:	2801      	cmp	r0, #1
  40056e:	d003      	beq.n	400578 <HAL_RCC_HCPU_GetDLLFreq+0xc>
  400570:	2802      	cmp	r0, #2
  400572:	d00e      	beq.n	400592 <HAL_RCC_HCPU_GetDLLFreq+0x26>
  400574:	2000      	movs	r0, #0
  400576:	4770      	bx	lr
  400578:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
  40057c:	6adb      	ldr	r3, [r3, #44]	@ 0x2c
  40057e:	b163      	cbz	r3, 40059a <HAL_RCC_HCPU_GetDLLFreq+0x2e>
  400580:	f013 0001 	ands.w	r0, r3, #1
  400584:	d00a      	beq.n	40059c <HAL_RCC_HCPU_GetDLLFreq+0x30>
  400586:	4806      	ldr	r0, [pc, #24]	@ (4005a0 <HAL_RCC_HCPU_GetDLLFreq+0x34>)
  400588:	f3c3 0383 	ubfx	r3, r3, #2, #4
  40058c:	fb03 0000 	mla	r0, r3, r0, r0
  400590:	4770      	bx	lr
  400592:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
  400596:	6b1b      	ldr	r3, [r3, #48]	@ 0x30
  400598:	e7f1      	b.n	40057e <HAL_RCC_HCPU_GetDLLFreq+0x12>
  40059a:	4618      	mov	r0, r3
  40059c:	4770      	bx	lr
  40059e:	bf00      	nop
  4005a0:	016e3600 	.word	0x016e3600

004005a4 <HAL_RCC_HCPU_GetDLL1Freq>:
  4005a4:	2001      	movs	r0, #1
  4005a6:	f7ff bfe1 	b.w	40056c <HAL_RCC_HCPU_GetDLLFreq>
	...

004005ac <HAL_RCC_GetSysCLKFreq>:
  4005ac:	2801      	cmp	r0, #1
  4005ae:	d108      	bne.n	4005c2 <HAL_RCC_GetSysCLKFreq+0x16>
  4005b0:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
  4005b4:	6a1b      	ldr	r3, [r3, #32]
  4005b6:	f003 0303 	and.w	r3, r3, #3
  4005ba:	2b03      	cmp	r3, #3
  4005bc:	d101      	bne.n	4005c2 <HAL_RCC_GetSysCLKFreq+0x16>
  4005be:	f7ff bff1 	b.w	4005a4 <HAL_RCC_HCPU_GetDLL1Freq>
  4005c2:	4801      	ldr	r0, [pc, #4]	@ (4005c8 <HAL_RCC_GetSysCLKFreq+0x1c>)
  4005c4:	4770      	bx	lr
  4005c6:	bf00      	nop
  4005c8:	02dc6c00 	.word	0x02dc6c00

004005cc <HAL_RCC_GetHCLKFreq>:
  4005cc:	1e02      	subs	r2, r0, #0
  4005ce:	bf08      	it	eq
  4005d0:	2202      	moveq	r2, #2
  4005d2:	b508      	push	{r3, lr}
  4005d4:	4610      	mov	r0, r2
  4005d6:	f7ff ffe9 	bl	4005ac <HAL_RCC_GetSysCLKFreq>
  4005da:	2a01      	cmp	r2, #1
  4005dc:	d002      	beq.n	4005e4 <HAL_RCC_GetHCLKFreq+0x18>
  4005de:	2a02      	cmp	r2, #2
  4005e0:	d00a      	beq.n	4005f8 <HAL_RCC_GetHCLKFreq+0x2c>
  4005e2:	e7fe      	b.n	4005e2 <HAL_RCC_GetHCLKFreq+0x16>
  4005e4:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
  4005e8:	6a5b      	ldr	r3, [r3, #36]	@ 0x24
  4005ea:	b2db      	uxtb	r3, r3
  4005ec:	2b01      	cmp	r3, #1
  4005ee:	bfb8      	it	lt
  4005f0:	2301      	movlt	r3, #1
  4005f2:	fbb0 f0f3 	udiv	r0, r0, r3
  4005f6:	bd08      	pop	{r3, pc}
  4005f8:	f04f 4380 	mov.w	r3, #1073741824	@ 0x40000000
  4005fc:	695b      	ldr	r3, [r3, #20]
  4005fe:	f003 033f 	and.w	r3, r3, #63	@ 0x3f
  400602:	e7f3      	b.n	4005ec <HAL_RCC_GetHCLKFreq+0x20>

00400604 <HAL_RCC_LCPU_SetDiv>:
  400604:	2800      	cmp	r0, #0
  400606:	b508      	push	{r3, lr}
  400608:	dd11      	ble.n	40062e <HAL_RCC_LCPU_SetDiv+0x2a>
  40060a:	2900      	cmp	r1, #0
  40060c:	db26      	blt.n	40065c <HAL_RCC_LCPU_SetDiv+0x58>
  40060e:	2801      	cmp	r0, #1
  400610:	d100      	bne.n	400614 <HAL_RCC_LCPU_SetDiv+0x10>
  400612:	b139      	cbz	r1, 400624 <HAL_RCC_LCPU_SetDiv+0x20>
  400614:	233f      	movs	r3, #63	@ 0x3f
  400616:	f443 63e0 	orr.w	r3, r3, #1792	@ 0x700
  40061a:	ea40 2001 	orr.w	r0, r0, r1, lsl #8
  40061e:	2a00      	cmp	r2, #0
  400620:	da0b      	bge.n	40063a <HAL_RCC_LCPU_SetDiv+0x36>
  400622:	e00e      	b.n	400642 <HAL_RCC_LCPU_SetDiv+0x3e>
  400624:	4601      	mov	r1, r0
  400626:	e7f5      	b.n	400614 <HAL_RCC_LCPU_SetDiv+0x10>
  400628:	2000      	movs	r0, #0
  40062a:	4603      	mov	r3, r0
  40062c:	e7f3      	b.n	400616 <HAL_RCC_LCPU_SetDiv+0x12>
  40062e:	2900      	cmp	r1, #0
  400630:	dafa      	bge.n	400628 <HAL_RCC_LCPU_SetDiv+0x24>
  400632:	2a00      	cmp	r2, #0
  400634:	db0c      	blt.n	400650 <HAL_RCC_LCPU_SetDiv+0x4c>
  400636:	2000      	movs	r0, #0
  400638:	4603      	mov	r3, r0
  40063a:	f443 43e0 	orr.w	r3, r3, #28672	@ 0x7000
  40063e:	ea40 3002 	orr.w	r0, r0, r2, lsl #12
  400642:	f04f 4180 	mov.w	r1, #1073741824	@ 0x40000000
  400646:	694a      	ldr	r2, [r1, #20]
  400648:	ea22 0303 	bic.w	r3, r2, r3
  40064c:	4303      	orrs	r3, r0
  40064e:	614b      	str	r3, [r1, #20]
  400650:	2002      	movs	r0, #2
  400652:	f7ff ffbb 	bl	4005cc <HAL_RCC_GetHCLKFreq>
  400656:	4b02      	ldr	r3, [pc, #8]	@ (400660 <HAL_RCC_LCPU_SetDiv+0x5c>)
  400658:	6018      	str	r0, [r3, #0]
  40065a:	bd08      	pop	{r3, pc}
  40065c:	233f      	movs	r3, #63	@ 0x3f
  40065e:	e7de      	b.n	40061e <HAL_RCC_LCPU_SetDiv+0x1a>
  400660:	2040315c 	.word	0x2040315c

00400664 <HAL_RCC_MspInit>:
  400664:	4770      	bx	lr

00400666 <HAL_RCC_Init>:
  400666:	f04f 42a0 	mov.w	r2, #1342177280	@ 0x50000000
  40066a:	b508      	push	{r3, lr}
  40066c:	6c13      	ldr	r3, [r2, #64]	@ 0x40
  40066e:	f043 0302 	orr.w	r3, r3, #2
  400672:	6413      	str	r3, [r2, #64]	@ 0x40
  400674:	f7ff fff6 	bl	400664 <HAL_RCC_MspInit>
  400678:	bd08      	pop	{r3, pc}

0040067a <circular_buf_data_len>:
  40067a:	b510      	push	{r4, lr}
  40067c:	4602      	mov	r2, r0
  40067e:	e9d0 1402 	ldrd	r1, r4, [r0, #8]
  400682:	0c0b      	lsrs	r3, r1, #16
  400684:	0c20      	lsrs	r0, r4, #16
  400686:	4283      	cmp	r3, r0
  400688:	d005      	beq.n	400696 <circular_buf_data_len+0x1c>
  40068a:	d30a      	bcc.n	4006a2 <circular_buf_data_len+0x28>
  40068c:	f9b2 2010 	ldrsh.w	r2, [r2, #16]
  400690:	4402      	add	r2, r0
  400692:	1ad0      	subs	r0, r2, r3
  400694:	e004      	b.n	4006a0 <circular_buf_data_len+0x26>
  400696:	4061      	eors	r1, r4
  400698:	b288      	uxth	r0, r1
  40069a:	b108      	cbz	r0, 4006a0 <circular_buf_data_len+0x26>
  40069c:	f9b2 0010 	ldrsh.w	r0, [r2, #16]
  4006a0:	bd10      	pop	{r4, pc}
  4006a2:	1ac0      	subs	r0, r0, r3
  4006a4:	e7fc      	b.n	4006a0 <circular_buf_data_len+0x26>
	...

004006a8 <is_valid_handle>:
  4006a8:	4a08      	ldr	r2, [pc, #32]	@ (4006cc <is_valid_handle+0x24>)
  4006aa:	4603      	mov	r3, r0
  4006ac:	7810      	ldrb	r0, [r2, #0]
  4006ae:	b160      	cbz	r0, 4006ca <is_valid_handle+0x22>
  4006b0:	f1a3 000a 	sub.w	r0, r3, #10
  4006b4:	2803      	cmp	r0, #3
  4006b6:	d807      	bhi.n	4006c8 <is_valid_handle+0x20>
  4006b8:	2330      	movs	r3, #48	@ 0x30
  4006ba:	fb03 2200 	mla	r2, r3, r0, r2
  4006be:	7e10      	ldrb	r0, [r2, #24]
  4006c0:	38ff      	subs	r0, #255	@ 0xff
  4006c2:	bf18      	it	ne
  4006c4:	2001      	movne	r0, #1
  4006c6:	4770      	bx	lr
  4006c8:	2000      	movs	r0, #0
  4006ca:	4770      	bx	lr
  4006cc:	20403674 	.word	0x20403674

004006d0 <ipc_queue_data_ind>:
  4006d0:	b570      	push	{r4, r5, r6, lr}
  4006d2:	4605      	mov	r5, r0
  4006d4:	f7ff ffe8 	bl	4006a8 <is_valid_handle>
  4006d8:	b1a8      	cbz	r0, 400706 <ipc_queue_data_ind+0x36>
  4006da:	2330      	movs	r3, #48	@ 0x30
  4006dc:	4c0a      	ldr	r4, [pc, #40]	@ (400708 <ipc_queue_data_ind+0x38>)
  4006de:	f1a5 060a 	sub.w	r6, r5, #10
  4006e2:	fb03 4306 	mla	r3, r3, r6, r4
  4006e6:	791a      	ldrb	r2, [r3, #4]
  4006e8:	b16a      	cbz	r2, 400706 <ipc_queue_data_ind+0x36>
  4006ea:	68d8      	ldr	r0, [r3, #12]
  4006ec:	b108      	cbz	r0, 4006f2 <ipc_queue_data_ind+0x22>
  4006ee:	f7ff ffc4 	bl	40067a <circular_buf_data_len>
  4006f2:	2330      	movs	r3, #48	@ 0x30
  4006f4:	fb03 4406 	mla	r4, r3, r6, r4
  4006f8:	60a0      	str	r0, [r4, #8]
  4006fa:	4601      	mov	r1, r0
  4006fc:	6ae3      	ldr	r3, [r4, #44]	@ 0x2c
  4006fe:	4628      	mov	r0, r5
  400700:	e8bd 4070 	ldmia.w	sp!, {r4, r5, r6, lr}
  400704:	4718      	bx	r3
  400706:	bd70      	pop	{r4, r5, r6, pc}
  400708:	20403674 	.word	0x20403674

0040070c <ipc_queue_data_ind_rom>:
  40070c:	f7ff bfe0 	b.w	4006d0 <ipc_queue_data_ind>

00400710 <hcpu2lcpu_notification_callback>:
  400710:	2907      	cmp	r1, #7
  400712:	b510      	push	{r4, lr}
  400714:	460c      	mov	r4, r1
  400716:	d904      	bls.n	400722 <hcpu2lcpu_notification_callback+0x12>
  400718:	2234      	movs	r2, #52	@ 0x34
  40071a:	490a      	ldr	r1, [pc, #40]	@ (400744 <hcpu2lcpu_notification_callback+0x34>)
  40071c:	480a      	ldr	r0, [pc, #40]	@ (400748 <hcpu2lcpu_notification_callback+0x38>)
  40071e:	f000 fbbf 	bl	400ea0 <rt_assert_handler>
  400722:	4b0a      	ldr	r3, [pc, #40]	@ (40074c <hcpu2lcpu_notification_callback+0x3c>)
  400724:	6a5a      	ldr	r2, [r3, #36]	@ 0x24
  400726:	40e2      	lsrs	r2, r4
  400728:	07d2      	lsls	r2, r2, #31
  40072a:	d503      	bpl.n	400734 <hcpu2lcpu_notification_callback+0x24>
  40072c:	b91c      	cbnz	r4, 400736 <hcpu2lcpu_notification_callback+0x26>
  40072e:	6a98      	ldr	r0, [r3, #40]	@ 0x28
  400730:	f7ff ffec 	bl	40070c <ipc_queue_data_ind_rom>
  400734:	bd10      	pop	{r4, pc}
  400736:	eb03 0384 	add.w	r3, r3, r4, lsl #2
  40073a:	6a98      	ldr	r0, [r3, #40]	@ 0x28
  40073c:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  400740:	f7ff bfc6 	b.w	4006d0 <ipc_queue_data_ind>
  400744:	00402d65 	.word	0x00402d65
  400748:	004027b4 	.word	0x004027b4
  40074c:	20403160 	.word	0x20403160

00400750 <HCPU2LCPU_IRQHandler>:
  400750:	b508      	push	{r3, lr}
  400752:	f000 faf3 	bl	400d3c <rt_interrupt_enter>
  400756:	4803      	ldr	r0, [pc, #12]	@ (400764 <HCPU2LCPU_IRQHandler+0x14>)
  400758:	f7ff fef6 	bl	400548 <HAL_MAILBOX_IRQHandler>
  40075c:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  400760:	f000 bb02 	b.w	400d68 <rt_interrupt_leave>
  400764:	204031a8 	.word	0x204031a8

00400768 <sys_init_debug_trigger>:
  400768:	b508      	push	{r3, lr}
  40076a:	4a06      	ldr	r2, [pc, #24]	@ (400784 <sys_init_debug_trigger+0x1c>)
  40076c:	4806      	ldr	r0, [pc, #24]	@ (400788 <sys_init_debug_trigger+0x20>)
  40076e:	6893      	ldr	r3, [r2, #8]
  400770:	f043 5300 	orr.w	r3, r3, #536870912	@ 0x20000000
  400774:	6093      	str	r3, [r2, #8]
  400776:	f000 fb8d 	bl	400e94 <rt_assert_set_hook>
  40077a:	4804      	ldr	r0, [pc, #16]	@ (40078c <sys_init_debug_trigger+0x24>)
  40077c:	f001 fe9a 	bl	4024b4 <rt_hw_exception_install>
  400780:	2000      	movs	r0, #0
  400782:	bd08      	pop	{r3, pc}
  400784:	4000f000 	.word	0x4000f000
  400788:	00400791 	.word	0x00400791
  40078c:	004007b1 	.word	0x004007b1

00400790 <assert_hook>:
  400790:	b510      	push	{r4, lr}
  400792:	4c06      	ldr	r4, [pc, #24]	@ (4007ac <assert_hook+0x1c>)
  400794:	68a3      	ldr	r3, [r4, #8]
  400796:	005b      	lsls	r3, r3, #1
  400798:	d406      	bmi.n	4007a8 <assert_hook+0x18>
  40079a:	2001      	movs	r0, #1
  40079c:	f7ff feb8 	bl	400510 <HAL_LPAON_WakeCore>
  4007a0:	68a3      	ldr	r3, [r4, #8]
  4007a2:	f043 5380 	orr.w	r3, r3, #268435456	@ 0x10000000
  4007a6:	60a3      	str	r3, [r4, #8]
  4007a8:	bd10      	pop	{r4, pc}
  4007aa:	bf00      	nop
  4007ac:	4000f000 	.word	0x4000f000

004007b0 <exception_handler>:
  4007b0:	b510      	push	{r4, lr}
  4007b2:	4c06      	ldr	r4, [pc, #24]	@ (4007cc <exception_handler+0x1c>)
  4007b4:	68a3      	ldr	r3, [r4, #8]
  4007b6:	005b      	lsls	r3, r3, #1
  4007b8:	d406      	bmi.n	4007c8 <exception_handler+0x18>
  4007ba:	2001      	movs	r0, #1
  4007bc:	f7ff fea8 	bl	400510 <HAL_LPAON_WakeCore>
  4007c0:	68a3      	ldr	r3, [r4, #8]
  4007c2:	f043 5380 	orr.w	r3, r3, #268435456	@ 0x10000000
  4007c6:	60a3      	str	r3, [r4, #8]
  4007c8:	2001      	movs	r0, #1
  4007ca:	bd10      	pop	{r4, pc}
  4007cc:	4000f000 	.word	0x4000f000

004007d0 <DBG_Trigger_IRQHandler>:
  4007d0:	b508      	push	{r3, lr}
  4007d2:	f000 fab3 	bl	400d3c <rt_interrupt_enter>
  4007d6:	f240 1279 	movw	r2, #377	@ 0x179
  4007da:	4904      	ldr	r1, [pc, #16]	@ (4007ec <DBG_Trigger_IRQHandler+0x1c>)
  4007dc:	4804      	ldr	r0, [pc, #16]	@ (4007f0 <DBG_Trigger_IRQHandler+0x20>)
  4007de:	f000 fb5f 	bl	400ea0 <rt_assert_handler>
  4007e2:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  4007e6:	f000 babf 	b.w	400d68 <rt_interrupt_leave>
  4007ea:	bf00      	nop
  4007ec:	00402d85 	.word	0x00402d85
  4007f0:	00402a35 	.word	0x00402a35

004007f4 <lcpu_thread_init_hook>:
  4007f4:	b510      	push	{r4, lr}
  4007f6:	6ac2      	ldr	r2, [r0, #44]	@ 0x2c
  4007f8:	6a81      	ldr	r1, [r0, #40]	@ 0x28
  4007fa:	3a04      	subs	r2, #4
  4007fc:	4604      	mov	r4, r0
  4007fe:	440a      	add	r2, r1
  400800:	4b05      	ldr	r3, [pc, #20]	@ (400818 <lcpu_thread_init_hook+0x24>)
  400802:	e9d0 0108 	ldrd	r0, r1, [r0, #32]
  400806:	f001 fe33 	bl	402470 <rt_hw_stack_init>
  40080a:	61e0      	str	r0, [r4, #28]
  40080c:	6aa1      	ldr	r1, [r4, #40]	@ 0x28
  40080e:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  400812:	f001 be4d 	b.w	4024b0 <rt_hw_set_stack_limit>
  400816:	bf00      	nop
  400818:	004018f9 	.word	0x004018f9

0040081c <rt_hw_systick_init>:
  40081c:	b508      	push	{r3, lr}
  40081e:	2000      	movs	r0, #0
  400820:	f7ff fed4 	bl	4005cc <HAL_RCC_GetHCLKFreq>
  400824:	f44f 737a 	mov.w	r3, #1000	@ 0x3e8
  400828:	fbb0 f0f3 	udiv	r0, r0, r3
  40082c:	f002 fc5c 	bl	4030e8 <HAL_SYSTICK_Config>
  400830:	2004      	movs	r0, #4
  400832:	f7ff fe53 	bl	4004dc <HAL_SYSTICK_CLKSourceConfig>
  400836:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  40083a:	2200      	movs	r2, #0
  40083c:	f04f 30ff 	mov.w	r0, #4294967295
  400840:	4611      	mov	r1, r2
  400842:	f7ff be15 	b.w	400470 <HAL_NVIC_SetPriority>
	...

00400848 <SysTick_Handler>:
  400848:	b508      	push	{r3, lr}
  40084a:	f000 fa77 	bl	400d3c <rt_interrupt_enter>
  40084e:	4b05      	ldr	r3, [pc, #20]	@ (400864 <SysTick_Handler+0x1c>)
  400850:	69db      	ldr	r3, [r3, #28]
  400852:	f7ff fde1 	bl	400418 <HAL_IncTick>
  400856:	f000 f82b 	bl	4008b0 <rt_tick_increase>
  40085a:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  40085e:	f000 ba83 	b.w	400d68 <rt_interrupt_leave>
  400862:	bf00      	nop
  400864:	40040000 	.word	0x40040000

00400868 <HAL_InitTick>:
  400868:	2000      	movs	r0, #0
  40086a:	4770      	bx	lr

0040086c <rt_hw_preboard_init>:
  40086c:	4770      	bx	lr
	...

00400870 <rt_hw_board_init>:
  400870:	b508      	push	{r3, lr}
  400872:	f7ff fffb 	bl	40086c <rt_hw_preboard_init>
  400876:	f7ff fdbe 	bl	4003f6 <HAL_Init>
  40087a:	4807      	ldr	r0, [pc, #28]	@ (400898 <rt_hw_board_init+0x28>)
  40087c:	f001 f86a 	bl	401954 <rt_thread_inited_sethook>
  400880:	f7ff fc86 	bl	400190 <SystemClock_Config>
  400884:	f7ff ffca 	bl	40081c <rt_hw_systick_init>
  400888:	4904      	ldr	r1, [pc, #16]	@ (40089c <rt_hw_board_init+0x2c>)
  40088a:	4805      	ldr	r0, [pc, #20]	@ (4008a0 <rt_hw_board_init+0x30>)
  40088c:	f000 fb98 	bl	400fc0 <rt_system_heap_init>
  400890:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  400894:	f000 b82e 	b.w	4008f4 <rt_components_board_init>
  400898:	004007f5 	.word	0x004007f5
  40089c:	20405b00 	.word	0x20405b00
  4008a0:	20403e7c 	.word	0x20403e7c

004008a4 <rt_tick_get>:
  4008a4:	4b01      	ldr	r3, [pc, #4]	@ (4008ac <rt_tick_get+0x8>)
  4008a6:	6818      	ldr	r0, [r3, #0]
  4008a8:	4770      	bx	lr
  4008aa:	bf00      	nop
  4008ac:	20403738 	.word	0x20403738

004008b0 <rt_tick_increase>:
  4008b0:	b508      	push	{r3, lr}
  4008b2:	4a09      	ldr	r2, [pc, #36]	@ (4008d8 <rt_tick_increase+0x28>)
  4008b4:	6813      	ldr	r3, [r2, #0]
  4008b6:	3301      	adds	r3, #1
  4008b8:	6013      	str	r3, [r2, #0]
  4008ba:	f001 f851 	bl	401960 <rt_thread_self>
  4008be:	6c83      	ldr	r3, [r0, #72]	@ 0x48
  4008c0:	3b01      	subs	r3, #1
  4008c2:	6483      	str	r3, [r0, #72]	@ 0x48
  4008c4:	b91b      	cbnz	r3, 4008ce <rt_tick_increase+0x1e>
  4008c6:	6c43      	ldr	r3, [r0, #68]	@ 0x44
  4008c8:	6483      	str	r3, [r0, #72]	@ 0x48
  4008ca:	f001 f893 	bl	4019f4 <rt_thread_yield>
  4008ce:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  4008d2:	f001 bc75 	b.w	4021c0 <rt_timer_check>
  4008d6:	bf00      	nop
  4008d8:	20403738 	.word	0x20403738

004008dc <rt_tick_from_millisecond>:
  4008dc:	ea40 70e0 	orr.w	r0, r0, r0, asr #31
  4008e0:	4770      	bx	lr

004008e2 <rti_start>:
  4008e2:	2000      	movs	r0, #0
  4008e4:	4770      	bx	lr

004008e6 <rti_board_start>:
  4008e6:	2000      	movs	r0, #0
  4008e8:	4770      	bx	lr

004008ea <rti_board_end>:
  4008ea:	2000      	movs	r0, #0
  4008ec:	4770      	bx	lr

004008ee <rti_end>:
  4008ee:	2000      	movs	r0, #0
  4008f0:	4770      	bx	lr
	...

004008f4 <rt_components_board_init>:
  4008f4:	b538      	push	{r3, r4, r5, lr}
  4008f6:	4c04      	ldr	r4, [pc, #16]	@ (400908 <rt_components_board_init+0x14>)
  4008f8:	4d04      	ldr	r5, [pc, #16]	@ (40090c <rt_components_board_init+0x18>)
  4008fa:	42ac      	cmp	r4, r5
  4008fc:	d300      	bcc.n	400900 <rt_components_board_init+0xc>
  4008fe:	bd38      	pop	{r3, r4, r5, pc}
  400900:	f854 3b04 	ldr.w	r3, [r4], #4
  400904:	4798      	blx	r3
  400906:	e7f8      	b.n	4008fa <rt_components_board_init+0x6>
  400908:	0040312c 	.word	0x0040312c
  40090c:	00403130 	.word	0x00403130

00400910 <rt_components_init>:
  400910:	b538      	push	{r3, r4, r5, lr}
  400912:	4c05      	ldr	r4, [pc, #20]	@ (400928 <rt_components_init+0x18>)
  400914:	4d05      	ldr	r5, [pc, #20]	@ (40092c <rt_components_init+0x1c>)
  400916:	42ac      	cmp	r4, r5
  400918:	d300      	bcc.n	40091c <rt_components_init+0xc>
  40091a:	bd38      	pop	{r3, r4, r5, pc}
  40091c:	f854 3b04 	ldr.w	r3, [r4], #4
  400920:	2b00      	cmp	r3, #0
  400922:	d0f8      	beq.n	400916 <rt_components_init+0x6>
  400924:	4798      	blx	r3
  400926:	e7f6      	b.n	400916 <rt_components_init+0x6>
  400928:	00403130 	.word	0x00403130
  40092c:	0040313c 	.word	0x0040313c

00400930 <main_thread_entry>:
  400930:	230b      	movs	r3, #11
  400932:	b507      	push	{r0, r1, r2, lr}
  400934:	f88d 3006 	strb.w	r3, [sp, #6]
  400938:	f001 f812 	bl	401960 <rt_thread_self>
  40093c:	f890 3035 	ldrb.w	r3, [r0, #53]	@ 0x35
  400940:	f88d 3007 	strb.w	r3, [sp, #7]
  400944:	f001 f80c 	bl	401960 <rt_thread_self>
  400948:	f10d 0206 	add.w	r2, sp, #6
  40094c:	2102      	movs	r1, #2
  40094e:	f001 f9d5 	bl	401cfc <rt_thread_control>
  400952:	f7ff ffdd 	bl	400910 <rt_components_init>
  400956:	f001 f803 	bl	401960 <rt_thread_self>
  40095a:	2102      	movs	r1, #2
  40095c:	f10d 0207 	add.w	r2, sp, #7
  400960:	f001 f9cc 	bl	401cfc <rt_thread_control>
  400964:	f7ff fc15 	bl	400192 <main>
  400968:	b003      	add	sp, #12
  40096a:	f85d fb04 	ldr.w	pc, [sp], #4

0040096e <pre_main>:
  40096e:	4770      	bx	lr

00400970 <rt_application_init>:
  400970:	230a      	movs	r3, #10
  400972:	2214      	movs	r2, #20
  400974:	b513      	push	{r0, r1, r4, lr}
  400976:	490b      	ldr	r1, [pc, #44]	@ (4009a4 <rt_application_init+0x34>)
  400978:	e9cd 3200 	strd	r3, r2, [sp]
  40097c:	480a      	ldr	r0, [pc, #40]	@ (4009a8 <rt_application_init+0x38>)
  40097e:	f44f 6300 	mov.w	r3, #2048	@ 0x800
  400982:	2200      	movs	r2, #0
  400984:	f001 fa56 	bl	401e34 <rt_thread_create>
  400988:	4604      	mov	r4, r0
  40098a:	b928      	cbnz	r0, 400998 <rt_application_init+0x28>
  40098c:	f44f 72b3 	mov.w	r2, #358	@ 0x166
  400990:	4906      	ldr	r1, [pc, #24]	@ (4009ac <rt_application_init+0x3c>)
  400992:	4807      	ldr	r0, [pc, #28]	@ (4009b0 <rt_application_init+0x40>)
  400994:	f000 fa84 	bl	400ea0 <rt_assert_handler>
  400998:	4620      	mov	r0, r4
  40099a:	b002      	add	sp, #8
  40099c:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4009a0:	f001 b970 	b.w	401c84 <rt_thread_startup>
  4009a4:	00400931 	.word	0x00400931
  4009a8:	004027cd 	.word	0x004027cd
  4009ac:	00402d9c 	.word	0x00402d9c
  4009b0:	004027d2 	.word	0x004027d2

004009b4 <rtthread_startup>:
  4009b4:	b508      	push	{r3, lr}
  4009b6:	f001 fdab 	bl	402510 <rt_hw_interrupt_disable>
  4009ba:	f7ff ff59 	bl	400870 <rt_hw_board_init>
  4009be:	f000 fa48 	bl	400e52 <rt_show_version>
  4009c2:	f001 fce7 	bl	402394 <rt_system_timer_init>
  4009c6:	f000 fe45 	bl	401654 <rt_system_scheduler_init>
  4009ca:	f7ff ffd1 	bl	400970 <rt_application_init>
  4009ce:	f001 fce7 	bl	4023a0 <rt_system_timer_thread_init>
  4009d2:	f000 f869 	bl	400aa8 <rt_thread_idle_init>
  4009d6:	f000 fe61 	bl	40169c <rt_system_scheduler_start>
  4009da:	2000      	movs	r0, #0
  4009dc:	bd08      	pop	{r3, pc}

004009de <entry>:
  4009de:	b508      	push	{r3, lr}
  4009e0:	f7ff ffc5 	bl	40096e <pre_main>
  4009e4:	f7ff ffe6 	bl	4009b4 <rtthread_startup>
  4009e8:	2000      	movs	r0, #0
  4009ea:	bd08      	pop	{r3, pc}

004009ec <rt_thread_idle_excute>:
  4009ec:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  4009ee:	4e22      	ldr	r6, [pc, #136]	@ (400a78 <rt_thread_idle_excute+0x8c>)
  4009f0:	6833      	ldr	r3, [r6, #0]
  4009f2:	42b3      	cmp	r3, r6
  4009f4:	d100      	bne.n	4009f8 <rt_thread_idle_excute+0xc>
  4009f6:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
  4009f8:	f001 fd8a 	bl	402510 <rt_hw_interrupt_disable>
  4009fc:	4604      	mov	r4, r0
  4009fe:	f000 f9d5 	bl	400dac <rt_interrupt_get_nest>
  400a02:	b120      	cbz	r0, 400a0e <rt_thread_idle_excute+0x22>
  400a04:	2299      	movs	r2, #153	@ 0x99
  400a06:	491d      	ldr	r1, [pc, #116]	@ (400a7c <rt_thread_idle_excute+0x90>)
  400a08:	481d      	ldr	r0, [pc, #116]	@ (400a80 <rt_thread_idle_excute+0x94>)
  400a0a:	f000 fa49 	bl	400ea0 <rt_assert_handler>
  400a0e:	4620      	mov	r0, r4
  400a10:	f001 fd82 	bl	402518 <rt_hw_interrupt_enable>
  400a14:	f001 fd7c 	bl	402510 <rt_hw_interrupt_disable>
  400a18:	6833      	ldr	r3, [r6, #0]
  400a1a:	4607      	mov	r7, r0
  400a1c:	42b3      	cmp	r3, r6
  400a1e:	d01a      	beq.n	400a56 <rt_thread_idle_excute+0x6a>
  400a20:	6834      	ldr	r4, [r6, #0]
  400a22:	4625      	mov	r5, r4
  400a24:	6863      	ldr	r3, [r4, #4]
  400a26:	f855 2914 	ldr.w	r2, [r5], #-20
  400a2a:	6053      	str	r3, [r2, #4]
  400a2c:	6822      	ldr	r2, [r4, #0]
  400a2e:	601a      	str	r2, [r3, #0]
  400a30:	e9c4 4400 	strd	r4, r4, [r4]
  400a34:	f000 fef2 	bl	40181c <rt_enter_critical>
  400a38:	6ea3      	ldr	r3, [r4, #104]	@ 0x68
  400a3a:	b10b      	cbz	r3, 400a40 <rt_thread_idle_excute+0x54>
  400a3c:	4628      	mov	r0, r5
  400a3e:	4798      	blx	r3
  400a40:	4628      	mov	r0, r5
  400a42:	f000 fdc7 	bl	4015d4 <rt_object_is_systemobject>
  400a46:	2801      	cmp	r0, #1
  400a48:	d109      	bne.n	400a5e <rt_thread_idle_excute+0x72>
  400a4a:	4628      	mov	r0, r5
  400a4c:	f000 fd1e 	bl	40148c <rt_object_detach>
  400a50:	f000 fef2 	bl	401838 <rt_exit_critical>
  400a54:	4638      	mov	r0, r7
  400a56:	e8bd 40f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, lr}
  400a5a:	f001 bd5d 	b.w	402518 <rt_hw_interrupt_enable>
  400a5e:	f000 feeb 	bl	401838 <rt_exit_critical>
  400a62:	4638      	mov	r0, r7
  400a64:	f001 fd58 	bl	402518 <rt_hw_interrupt_enable>
  400a68:	6960      	ldr	r0, [r4, #20]
  400a6a:	f000 fc03 	bl	401274 <rt_free>
  400a6e:	4628      	mov	r0, r5
  400a70:	f000 fd7c 	bl	40156c <rt_object_delete>
  400a74:	e7bc      	b.n	4009f0 <rt_thread_idle_excute+0x4>
  400a76:	bf00      	nop
  400a78:	20403a48 	.word	0x20403a48
  400a7c:	00402db0 	.word	0x00402db0
  400a80:	00402a35 	.word	0x00402a35

00400a84 <rt_thread_idle_entry>:
  400a84:	b538      	push	{r3, r4, r5, lr}
  400a86:	2400      	movs	r4, #0
  400a88:	4d06      	ldr	r5, [pc, #24]	@ (400aa4 <rt_thread_idle_entry+0x20>)
  400a8a:	f855 3b04 	ldr.w	r3, [r5], #4
  400a8e:	b103      	cbz	r3, 400a92 <rt_thread_idle_entry+0xe>
  400a90:	4798      	blx	r3
  400a92:	3401      	adds	r4, #1
  400a94:	2c04      	cmp	r4, #4
  400a96:	d1f8      	bne.n	400a8a <rt_thread_idle_entry+0x6>
  400a98:	f7ff ffa8 	bl	4009ec <rt_thread_idle_excute>
  400a9c:	f001 fd9e 	bl	4025dc <rt_hw_cpu_idle>
  400aa0:	e7f1      	b.n	400a86 <rt_thread_idle_entry+0x2>
  400aa2:	bf00      	nop
  400aa4:	2040373c 	.word	0x2040373c

00400aa8 <rt_thread_idle_init>:
  400aa8:	b51f      	push	{r0, r1, r2, r3, r4, lr}
  400aaa:	231f      	movs	r3, #31
  400aac:	2220      	movs	r2, #32
  400aae:	e9cd 3202 	strd	r3, r2, [sp, #8]
  400ab2:	f44f 7300 	mov.w	r3, #512	@ 0x200
  400ab6:	9301      	str	r3, [sp, #4]
  400ab8:	4b06      	ldr	r3, [pc, #24]	@ (400ad4 <rt_thread_idle_init+0x2c>)
  400aba:	4a07      	ldr	r2, [pc, #28]	@ (400ad8 <rt_thread_idle_init+0x30>)
  400abc:	9300      	str	r3, [sp, #0]
  400abe:	4907      	ldr	r1, [pc, #28]	@ (400adc <rt_thread_idle_init+0x34>)
  400ac0:	2300      	movs	r3, #0
  400ac2:	4807      	ldr	r0, [pc, #28]	@ (400ae0 <rt_thread_idle_init+0x38>)
  400ac4:	f001 f9da 	bl	401e7c <rt_thread_init>
  400ac8:	4805      	ldr	r0, [pc, #20]	@ (400ae0 <rt_thread_idle_init+0x38>)
  400aca:	b005      	add	sp, #20
  400acc:	f85d eb04 	ldr.w	lr, [sp], #4
  400ad0:	f001 b8d8 	b.w	401c84 <rt_thread_startup>
  400ad4:	2040374c 	.word	0x2040374c
  400ad8:	00400a85 	.word	0x00400a85
  400adc:	004027e1 	.word	0x004027e1
  400ae0:	2040394c 	.word	0x2040394c

00400ae4 <rt_ipc_list_resume.isra.0>:
  400ae4:	3814      	subs	r0, #20
  400ae6:	f001 b889 	b.w	401bfc <rt_thread_resume>

00400aea <rt_ipc_list_suspend.isra.0>:
  400aea:	b570      	push	{r4, r5, r6, lr}
  400aec:	4616      	mov	r6, r2
  400aee:	4605      	mov	r5, r0
  400af0:	4608      	mov	r0, r1
  400af2:	460c      	mov	r4, r1
  400af4:	f000 ffae 	bl	401a54 <rt_thread_suspend>
  400af8:	b12e      	cbz	r6, 400b06 <rt_ipc_list_suspend.isra.0+0x1c>
  400afa:	2e01      	cmp	r6, #1
  400afc:	d000      	beq.n	400b00 <rt_ipc_list_suspend.isra.0+0x16>
  400afe:	bd70      	pop	{r4, r5, r6, pc}
  400b00:	682b      	ldr	r3, [r5, #0]
  400b02:	429d      	cmp	r5, r3
  400b04:	d108      	bne.n	400b18 <rt_ipc_list_suspend.isra.0+0x2e>
  400b06:	686a      	ldr	r2, [r5, #4]
  400b08:	f104 0314 	add.w	r3, r4, #20
  400b0c:	6013      	str	r3, [r2, #0]
  400b0e:	686a      	ldr	r2, [r5, #4]
  400b10:	61a2      	str	r2, [r4, #24]
  400b12:	606b      	str	r3, [r5, #4]
  400b14:	6165      	str	r5, [r4, #20]
  400b16:	e7f2      	b.n	400afe <rt_ipc_list_suspend.isra.0+0x14>
  400b18:	f894 1035 	ldrb.w	r1, [r4, #53]	@ 0x35
  400b1c:	f893 2021 	ldrb.w	r2, [r3, #33]	@ 0x21
  400b20:	4291      	cmp	r1, r2
  400b22:	d208      	bcs.n	400b36 <rt_ipc_list_suspend.isra.0+0x4c>
  400b24:	6859      	ldr	r1, [r3, #4]
  400b26:	f104 0214 	add.w	r2, r4, #20
  400b2a:	600a      	str	r2, [r1, #0]
  400b2c:	6859      	ldr	r1, [r3, #4]
  400b2e:	61a1      	str	r1, [r4, #24]
  400b30:	605a      	str	r2, [r3, #4]
  400b32:	6163      	str	r3, [r4, #20]
  400b34:	e7e3      	b.n	400afe <rt_ipc_list_suspend.isra.0+0x14>
  400b36:	681b      	ldr	r3, [r3, #0]
  400b38:	e7e3      	b.n	400b02 <rt_ipc_list_suspend.isra.0+0x18>
	...

00400b3c <rt_sem_init>:
  400b3c:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  400b3e:	460f      	mov	r7, r1
  400b40:	4615      	mov	r5, r2
  400b42:	461e      	mov	r6, r3
  400b44:	4604      	mov	r4, r0
  400b46:	b920      	cbnz	r0, 400b52 <rt_sem_init+0x16>
  400b48:	22ca      	movs	r2, #202	@ 0xca
  400b4a:	490c      	ldr	r1, [pc, #48]	@ (400b7c <rt_sem_init+0x40>)
  400b4c:	480c      	ldr	r0, [pc, #48]	@ (400b80 <rt_sem_init+0x44>)
  400b4e:	f000 f9a7 	bl	400ea0 <rt_assert_handler>
  400b52:	f5b5 3f80 	cmp.w	r5, #65536	@ 0x10000
  400b56:	d304      	bcc.n	400b62 <rt_sem_init+0x26>
  400b58:	22cb      	movs	r2, #203	@ 0xcb
  400b5a:	4908      	ldr	r1, [pc, #32]	@ (400b7c <rt_sem_init+0x40>)
  400b5c:	4809      	ldr	r0, [pc, #36]	@ (400b84 <rt_sem_init+0x48>)
  400b5e:	f000 f99f 	bl	400ea0 <rt_assert_handler>
  400b62:	4620      	mov	r0, r4
  400b64:	463a      	mov	r2, r7
  400b66:	2102      	movs	r1, #2
  400b68:	f000 fc46 	bl	4013f8 <rt_object_init>
  400b6c:	f104 0314 	add.w	r3, r4, #20
  400b70:	e9c4 3305 	strd	r3, r3, [r4, #20]
  400b74:	83a5      	strh	r5, [r4, #28]
  400b76:	7266      	strb	r6, [r4, #9]
  400b78:	2000      	movs	r0, #0
  400b7a:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
  400b7c:	00402de1 	.word	0x00402de1
  400b80:	004027e7 	.word	0x004027e7
  400b84:	004027f6 	.word	0x004027f6

00400b88 <rt_sem_take>:
  400b88:	e92d 41f3 	stmdb	sp!, {r0, r1, r4, r5, r6, r7, r8, lr}
  400b8c:	4604      	mov	r4, r0
  400b8e:	9101      	str	r1, [sp, #4]
  400b90:	b928      	cbnz	r0, 400b9e <rt_sem_take+0x16>
  400b92:	f44f 72a4 	mov.w	r2, #328	@ 0x148
  400b96:	4946      	ldr	r1, [pc, #280]	@ (400cb0 <rt_sem_take+0x128>)
  400b98:	4846      	ldr	r0, [pc, #280]	@ (400cb4 <rt_sem_take+0x12c>)
  400b9a:	f000 f981 	bl	400ea0 <rt_assert_handler>
  400b9e:	4620      	mov	r0, r4
  400ba0:	f000 fd2a 	bl	4015f8 <rt_object_get_type>
  400ba4:	2802      	cmp	r0, #2
  400ba6:	d005      	beq.n	400bb4 <rt_sem_take+0x2c>
  400ba8:	f240 1249 	movw	r2, #329	@ 0x149
  400bac:	4940      	ldr	r1, [pc, #256]	@ (400cb0 <rt_sem_take+0x128>)
  400bae:	4842      	ldr	r0, [pc, #264]	@ (400cb8 <rt_sem_take+0x130>)
  400bb0:	f000 f976 	bl	400ea0 <rt_assert_handler>
  400bb4:	4b41      	ldr	r3, [pc, #260]	@ (400cbc <rt_sem_take+0x134>)
  400bb6:	681b      	ldr	r3, [r3, #0]
  400bb8:	b10b      	cbz	r3, 400bbe <rt_sem_take+0x36>
  400bba:	4620      	mov	r0, r4
  400bbc:	4798      	blx	r3
  400bbe:	f001 fca7 	bl	402510 <rt_hw_interrupt_disable>
  400bc2:	8ba3      	ldrh	r3, [r4, #28]
  400bc4:	4607      	mov	r7, r0
  400bc6:	b14b      	cbz	r3, 400bdc <rt_sem_take+0x54>
  400bc8:	3b01      	subs	r3, #1
  400bca:	83a3      	strh	r3, [r4, #28]
  400bcc:	f001 fca4 	bl	402518 <rt_hw_interrupt_enable>
  400bd0:	4b3b      	ldr	r3, [pc, #236]	@ (400cc0 <rt_sem_take+0x138>)
  400bd2:	681b      	ldr	r3, [r3, #0]
  400bd4:	2b00      	cmp	r3, #0
  400bd6:	d168      	bne.n	400caa <rt_sem_take+0x122>
  400bd8:	2000      	movs	r0, #0
  400bda:	e005      	b.n	400be8 <rt_sem_take+0x60>
  400bdc:	9b01      	ldr	r3, [sp, #4]
  400bde:	b933      	cbnz	r3, 400bee <rt_sem_take+0x66>
  400be0:	f001 fc9a 	bl	402518 <rt_hw_interrupt_enable>
  400be4:	f06f 0001 	mvn.w	r0, #1
  400be8:	b002      	add	sp, #8
  400bea:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
  400bee:	f001 fc8f 	bl	402510 <rt_hw_interrupt_disable>
  400bf2:	4605      	mov	r5, r0
  400bf4:	f000 feb4 	bl	401960 <rt_thread_self>
  400bf8:	b928      	cbnz	r0, 400c06 <rt_sem_take+0x7e>
  400bfa:	f240 1269 	movw	r2, #361	@ 0x169
  400bfe:	492c      	ldr	r1, [pc, #176]	@ (400cb0 <rt_sem_take+0x128>)
  400c00:	4830      	ldr	r0, [pc, #192]	@ (400cc4 <rt_sem_take+0x13c>)
  400c02:	f000 f94d 	bl	400ea0 <rt_assert_handler>
  400c06:	f001 fc83 	bl	402510 <rt_hw_interrupt_disable>
  400c0a:	4606      	mov	r6, r0
  400c0c:	f000 fe32 	bl	401874 <rt_critical_level>
  400c10:	b128      	cbz	r0, 400c1e <rt_sem_take+0x96>
  400c12:	f240 1269 	movw	r2, #361	@ 0x169
  400c16:	4926      	ldr	r1, [pc, #152]	@ (400cb0 <rt_sem_take+0x128>)
  400c18:	482a      	ldr	r0, [pc, #168]	@ (400cc4 <rt_sem_take+0x13c>)
  400c1a:	f000 f941 	bl	400ea0 <rt_assert_handler>
  400c1e:	4630      	mov	r0, r6
  400c20:	f001 fc7a 	bl	402518 <rt_hw_interrupt_enable>
  400c24:	f001 fc74 	bl	402510 <rt_hw_interrupt_disable>
  400c28:	4606      	mov	r6, r0
  400c2a:	f000 f8bf 	bl	400dac <rt_interrupt_get_nest>
  400c2e:	b128      	cbz	r0, 400c3c <rt_sem_take+0xb4>
  400c30:	f240 1269 	movw	r2, #361	@ 0x169
  400c34:	491e      	ldr	r1, [pc, #120]	@ (400cb0 <rt_sem_take+0x128>)
  400c36:	4823      	ldr	r0, [pc, #140]	@ (400cc4 <rt_sem_take+0x13c>)
  400c38:	f000 f932 	bl	400ea0 <rt_assert_handler>
  400c3c:	4630      	mov	r0, r6
  400c3e:	f001 fc6b 	bl	402518 <rt_hw_interrupt_enable>
  400c42:	4628      	mov	r0, r5
  400c44:	f001 fc68 	bl	402518 <rt_hw_interrupt_enable>
  400c48:	f04f 0800 	mov.w	r8, #0
  400c4c:	f000 fe88 	bl	401960 <rt_thread_self>
  400c50:	f8c0 8030 	str.w	r8, [r0, #48]	@ 0x30
  400c54:	4601      	mov	r1, r0
  400c56:	4605      	mov	r5, r0
  400c58:	7a62      	ldrb	r2, [r4, #9]
  400c5a:	f104 0014 	add.w	r0, r4, #20
  400c5e:	f7ff ff44 	bl	400aea <rt_ipc_list_suspend.isra.0>
  400c62:	9b01      	ldr	r3, [sp, #4]
  400c64:	4543      	cmp	r3, r8
  400c66:	dd09      	ble.n	400c7c <rt_sem_take+0xf4>
  400c68:	f105 064c 	add.w	r6, r5, #76	@ 0x4c
  400c6c:	4641      	mov	r1, r8
  400c6e:	4630      	mov	r0, r6
  400c70:	aa01      	add	r2, sp, #4
  400c72:	f001 fa59 	bl	402128 <rt_timer_control>
  400c76:	4630      	mov	r0, r6
  400c78:	f001 f99c 	bl	401fb4 <rt_timer_start>
  400c7c:	4638      	mov	r0, r7
  400c7e:	f001 fc4b 	bl	402518 <rt_hw_interrupt_enable>
  400c82:	f001 fc45 	bl	402510 <rt_hw_interrupt_disable>
  400c86:	2801      	cmp	r0, #1
  400c88:	4606      	mov	r6, r0
  400c8a:	d105      	bne.n	400c98 <rt_sem_take+0x110>
  400c8c:	f240 128b 	movw	r2, #395	@ 0x18b
  400c90:	4907      	ldr	r1, [pc, #28]	@ (400cb0 <rt_sem_take+0x128>)
  400c92:	480c      	ldr	r0, [pc, #48]	@ (400cc4 <rt_sem_take+0x13c>)
  400c94:	f000 f904 	bl	400ea0 <rt_assert_handler>
  400c98:	4630      	mov	r0, r6
  400c9a:	f001 fc3d 	bl	402518 <rt_hw_interrupt_enable>
  400c9e:	f000 fd15 	bl	4016cc <rt_schedule>
  400ca2:	6b28      	ldr	r0, [r5, #48]	@ 0x30
  400ca4:	2800      	cmp	r0, #0
  400ca6:	d093      	beq.n	400bd0 <rt_sem_take+0x48>
  400ca8:	e79e      	b.n	400be8 <rt_sem_take+0x60>
  400caa:	4620      	mov	r0, r4
  400cac:	4798      	blx	r3
  400cae:	e793      	b.n	400bd8 <rt_sem_take+0x50>
  400cb0:	00402dd5 	.word	0x00402dd5
  400cb4:	004027e7 	.word	0x004027e7
  400cb8:	00402807 	.word	0x00402807
  400cbc:	20403a38 	.word	0x20403a38
  400cc0:	20403a34 	.word	0x20403a34
  400cc4:	00402a35 	.word	0x00402a35

00400cc8 <rt_sem_release>:
  400cc8:	b538      	push	{r3, r4, r5, lr}
  400cca:	4604      	mov	r4, r0
  400ccc:	b928      	cbnz	r0, 400cda <rt_sem_release+0x12>
  400cce:	f44f 72db 	mov.w	r2, #438	@ 0x1b6
  400cd2:	4916      	ldr	r1, [pc, #88]	@ (400d2c <rt_sem_release+0x64>)
  400cd4:	4816      	ldr	r0, [pc, #88]	@ (400d30 <rt_sem_release+0x68>)
  400cd6:	f000 f8e3 	bl	400ea0 <rt_assert_handler>
  400cda:	4620      	mov	r0, r4
  400cdc:	f000 fc8c 	bl	4015f8 <rt_object_get_type>
  400ce0:	2802      	cmp	r0, #2
  400ce2:	d005      	beq.n	400cf0 <rt_sem_release+0x28>
  400ce4:	f240 12b7 	movw	r2, #439	@ 0x1b7
  400ce8:	4910      	ldr	r1, [pc, #64]	@ (400d2c <rt_sem_release+0x64>)
  400cea:	4812      	ldr	r0, [pc, #72]	@ (400d34 <rt_sem_release+0x6c>)
  400cec:	f000 f8d8 	bl	400ea0 <rt_assert_handler>
  400cf0:	4b11      	ldr	r3, [pc, #68]	@ (400d38 <rt_sem_release+0x70>)
  400cf2:	681b      	ldr	r3, [r3, #0]
  400cf4:	b10b      	cbz	r3, 400cfa <rt_sem_release+0x32>
  400cf6:	4620      	mov	r0, r4
  400cf8:	4798      	blx	r3
  400cfa:	f001 fc09 	bl	402510 <rt_hw_interrupt_disable>
  400cfe:	4623      	mov	r3, r4
  400d00:	4605      	mov	r5, r0
  400d02:	f853 0f14 	ldr.w	r0, [r3, #20]!
  400d06:	4298      	cmp	r0, r3
  400d08:	d00a      	beq.n	400d20 <rt_sem_release+0x58>
  400d0a:	f7ff feeb 	bl	400ae4 <rt_ipc_list_resume.isra.0>
  400d0e:	2401      	movs	r4, #1
  400d10:	4628      	mov	r0, r5
  400d12:	f001 fc01 	bl	402518 <rt_hw_interrupt_enable>
  400d16:	b10c      	cbz	r4, 400d1c <rt_sem_release+0x54>
  400d18:	f000 fcd8 	bl	4016cc <rt_schedule>
  400d1c:	2000      	movs	r0, #0
  400d1e:	bd38      	pop	{r3, r4, r5, pc}
  400d20:	8ba3      	ldrh	r3, [r4, #28]
  400d22:	3301      	adds	r3, #1
  400d24:	83a3      	strh	r3, [r4, #28]
  400d26:	2400      	movs	r4, #0
  400d28:	e7f2      	b.n	400d10 <rt_sem_release+0x48>
  400d2a:	bf00      	nop
  400d2c:	00402dc6 	.word	0x00402dc6
  400d30:	004027e7 	.word	0x004027e7
  400d34:	00402807 	.word	0x00402807
  400d38:	20403a30 	.word	0x20403a30

00400d3c <rt_interrupt_enter>:
  400d3c:	b510      	push	{r4, lr}
  400d3e:	f001 fbe7 	bl	402510 <rt_hw_interrupt_disable>
  400d42:	4a07      	ldr	r2, [pc, #28]	@ (400d60 <rt_interrupt_enter+0x24>)
  400d44:	4604      	mov	r4, r0
  400d46:	7813      	ldrb	r3, [r2, #0]
  400d48:	3301      	adds	r3, #1
  400d4a:	b2db      	uxtb	r3, r3
  400d4c:	7013      	strb	r3, [r2, #0]
  400d4e:	4b05      	ldr	r3, [pc, #20]	@ (400d64 <rt_interrupt_enter+0x28>)
  400d50:	681b      	ldr	r3, [r3, #0]
  400d52:	b103      	cbz	r3, 400d56 <rt_interrupt_enter+0x1a>
  400d54:	4798      	blx	r3
  400d56:	4620      	mov	r0, r4
  400d58:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  400d5c:	f001 bbdc 	b.w	402518 <rt_hw_interrupt_enable>
  400d60:	204039d0 	.word	0x204039d0
  400d64:	204039d8 	.word	0x204039d8

00400d68 <rt_interrupt_leave>:
  400d68:	b538      	push	{r3, r4, r5, lr}
  400d6a:	f001 fbd1 	bl	402510 <rt_hw_interrupt_disable>
  400d6e:	4d0b      	ldr	r5, [pc, #44]	@ (400d9c <rt_interrupt_leave+0x34>)
  400d70:	4604      	mov	r4, r0
  400d72:	782b      	ldrb	r3, [r5, #0]
  400d74:	b923      	cbnz	r3, 400d80 <rt_interrupt_leave+0x18>
  400d76:	2262      	movs	r2, #98	@ 0x62
  400d78:	4909      	ldr	r1, [pc, #36]	@ (400da0 <rt_interrupt_leave+0x38>)
  400d7a:	480a      	ldr	r0, [pc, #40]	@ (400da4 <rt_interrupt_leave+0x3c>)
  400d7c:	f000 f890 	bl	400ea0 <rt_assert_handler>
  400d80:	782b      	ldrb	r3, [r5, #0]
  400d82:	3b01      	subs	r3, #1
  400d84:	b2db      	uxtb	r3, r3
  400d86:	702b      	strb	r3, [r5, #0]
  400d88:	4b07      	ldr	r3, [pc, #28]	@ (400da8 <rt_interrupt_leave+0x40>)
  400d8a:	681b      	ldr	r3, [r3, #0]
  400d8c:	b103      	cbz	r3, 400d90 <rt_interrupt_leave+0x28>
  400d8e:	4798      	blx	r3
  400d90:	4620      	mov	r0, r4
  400d92:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
  400d96:	f001 bbbf 	b.w	402518 <rt_hw_interrupt_enable>
  400d9a:	bf00      	nop
  400d9c:	204039d0 	.word	0x204039d0
  400da0:	00402ded 	.word	0x00402ded
  400da4:	0040287b 	.word	0x0040287b
  400da8:	204039d4 	.word	0x204039d4

00400dac <rt_interrupt_get_nest>:
  400dac:	4b01      	ldr	r3, [pc, #4]	@ (400db4 <rt_interrupt_get_nest+0x8>)
  400dae:	7818      	ldrb	r0, [r3, #0]
  400db0:	4770      	bx	lr
  400db2:	bf00      	nop
  400db4:	204039d0 	.word	0x204039d0

00400db8 <rt_strncpy.part.0>:
  400db8:	b530      	push	{r4, r5, lr}
  400dba:	3901      	subs	r1, #1
  400dbc:	f811 4f01 	ldrb.w	r4, [r1, #1]!
  400dc0:	4603      	mov	r3, r0
  400dc2:	4615      	mov	r5, r2
  400dc4:	f800 4b01 	strb.w	r4, [r0], #1
  400dc8:	3a01      	subs	r2, #1
  400dca:	b934      	cbnz	r4, 400dda <rt_strncpy.part.0+0x22>
  400dcc:	442b      	add	r3, r5
  400dce:	4298      	cmp	r0, r3
  400dd0:	d100      	bne.n	400dd4 <rt_strncpy.part.0+0x1c>
  400dd2:	bd30      	pop	{r4, r5, pc}
  400dd4:	f800 4b01 	strb.w	r4, [r0], #1
  400dd8:	e7f9      	b.n	400dce <rt_strncpy.part.0+0x16>
  400dda:	2a00      	cmp	r2, #0
  400ddc:	d1ee      	bne.n	400dbc <rt_strncpy.part.0+0x4>
  400dde:	e7f8      	b.n	400dd2 <rt_strncpy.part.0+0x1a>

00400de0 <rt_memset>:
  400de0:	2a03      	cmp	r2, #3
  400de2:	b5f0      	push	{r4, r5, r6, r7, lr}
  400de4:	d804      	bhi.n	400df0 <rt_memset+0x10>
  400de6:	4603      	mov	r3, r0
  400de8:	441a      	add	r2, r3
  400dea:	4293      	cmp	r3, r2
  400dec:	d127      	bne.n	400e3e <rt_memset+0x5e>
  400dee:	bdf0      	pop	{r4, r5, r6, r7, pc}
  400df0:	0783      	lsls	r3, r0, #30
  400df2:	d1f8      	bne.n	400de6 <rt_memset+0x6>
  400df4:	f04f 3301 	mov.w	r3, #16843009	@ 0x1010101
  400df8:	b2cc      	uxtb	r4, r1
  400dfa:	435c      	muls	r4, r3
  400dfc:	4615      	mov	r5, r2
  400dfe:	4603      	mov	r3, r0
  400e00:	2d0f      	cmp	r5, #15
  400e02:	f103 0310 	add.w	r3, r3, #16
  400e06:	d811      	bhi.n	400e2c <rt_memset+0x4c>
  400e08:	f002 030f 	and.w	r3, r2, #15
  400e0c:	461e      	mov	r6, r3
  400e0e:	f022 050f 	bic.w	r5, r2, #15
  400e12:	4405      	add	r5, r0
  400e14:	eb03 0c05 	add.w	ip, r3, r5
  400e18:	2e03      	cmp	r6, #3
  400e1a:	ebac 0706 	sub.w	r7, ip, r6
  400e1e:	d80b      	bhi.n	400e38 <rt_memset+0x58>
  400e20:	f003 030c 	and.w	r3, r3, #12
  400e24:	442b      	add	r3, r5
  400e26:	f002 0203 	and.w	r2, r2, #3
  400e2a:	e7dd      	b.n	400de8 <rt_memset+0x8>
  400e2c:	e943 4404 	strd	r4, r4, [r3, #-16]
  400e30:	e943 4402 	strd	r4, r4, [r3, #-8]
  400e34:	3d10      	subs	r5, #16
  400e36:	e7e3      	b.n	400e00 <rt_memset+0x20>
  400e38:	603c      	str	r4, [r7, #0]
  400e3a:	3e04      	subs	r6, #4
  400e3c:	e7ec      	b.n	400e18 <rt_memset+0x38>
  400e3e:	f803 1b01 	strb.w	r1, [r3], #1
  400e42:	e7d2      	b.n	400dea <rt_memset+0xa>

00400e44 <rt_strncpy>:
  400e44:	b510      	push	{r4, lr}
  400e46:	4604      	mov	r4, r0
  400e48:	b10a      	cbz	r2, 400e4e <rt_strncpy+0xa>
  400e4a:	f7ff ffb5 	bl	400db8 <rt_strncpy.part.0>
  400e4e:	4620      	mov	r0, r4
  400e50:	bd10      	pop	{r4, pc}

00400e52 <rt_show_version>:
  400e52:	4770      	bx	lr

00400e54 <rt_show_sys_info>:
  400e54:	4770      	bx	lr
	...

00400e58 <__rt_ffs>:
  400e58:	b1c8      	cbz	r0, 400e8e <__rt_ffs+0x36>
  400e5a:	f010 02ff 	ands.w	r2, r0, #255	@ 0xff
  400e5e:	4b0c      	ldr	r3, [pc, #48]	@ (400e90 <__rt_ffs+0x38>)
  400e60:	d002      	beq.n	400e68 <__rt_ffs+0x10>
  400e62:	5c98      	ldrb	r0, [r3, r2]
  400e64:	3001      	adds	r0, #1
  400e66:	4770      	bx	lr
  400e68:	f410 4f7f 	tst.w	r0, #65280	@ 0xff00
  400e6c:	d004      	beq.n	400e78 <__rt_ffs+0x20>
  400e6e:	f3c0 2007 	ubfx	r0, r0, #8, #8
  400e72:	5c18      	ldrb	r0, [r3, r0]
  400e74:	3009      	adds	r0, #9
  400e76:	4770      	bx	lr
  400e78:	f410 0f7f 	tst.w	r0, #16711680	@ 0xff0000
  400e7c:	d004      	beq.n	400e88 <__rt_ffs+0x30>
  400e7e:	f3c0 4007 	ubfx	r0, r0, #16, #8
  400e82:	5c18      	ldrb	r0, [r3, r0]
  400e84:	3011      	adds	r0, #17
  400e86:	4770      	bx	lr
  400e88:	0e00      	lsrs	r0, r0, #24
  400e8a:	5c18      	ldrb	r0, [r3, r0]
  400e8c:	3019      	adds	r0, #25
  400e8e:	4770      	bx	lr
  400e90:	00402e00 	.word	0x00402e00

00400e94 <rt_assert_set_hook>:
  400e94:	4b01      	ldr	r3, [pc, #4]	@ (400e9c <rt_assert_set_hook+0x8>)
  400e96:	6018      	str	r0, [r3, #0]
  400e98:	4770      	bx	lr
  400e9a:	bf00      	nop
  400e9c:	204039e0 	.word	0x204039e0

00400ea0 <rt_assert_handler>:
  400ea0:	2300      	movs	r3, #0
  400ea2:	b573      	push	{r0, r1, r4, r5, r6, lr}
  400ea4:	4616      	mov	r6, r2
  400ea6:	f88d 3007 	strb.w	r3, [sp, #7]
  400eaa:	4604      	mov	r4, r0
  400eac:	460d      	mov	r5, r1
  400eae:	f001 fb2f 	bl	402510 <rt_hw_interrupt_disable>
  400eb2:	4b0b      	ldr	r3, [pc, #44]	@ (400ee0 <rt_assert_handler+0x40>)
  400eb4:	681a      	ldr	r2, [r3, #0]
  400eb6:	b962      	cbnz	r2, 400ed2 <rt_assert_handler+0x32>
  400eb8:	2201      	movs	r2, #1
  400eba:	601a      	str	r2, [r3, #0]
  400ebc:	4b09      	ldr	r3, [pc, #36]	@ (400ee4 <rt_assert_handler+0x44>)
  400ebe:	681b      	ldr	r3, [r3, #0]
  400ec0:	b943      	cbnz	r3, 400ed4 <rt_assert_handler+0x34>
  400ec2:	f001 fbcb 	bl	40265c <rt_hw_fatal_error>
  400ec6:	f89d 3007 	ldrb.w	r3, [sp, #7]
  400eca:	2b00      	cmp	r3, #0
  400ecc:	d0fb      	beq.n	400ec6 <rt_assert_handler+0x26>
  400ece:	b002      	add	sp, #8
  400ed0:	bd70      	pop	{r4, r5, r6, pc}
  400ed2:	e7fe      	b.n	400ed2 <rt_assert_handler+0x32>
  400ed4:	4632      	mov	r2, r6
  400ed6:	4629      	mov	r1, r5
  400ed8:	4620      	mov	r0, r4
  400eda:	4798      	blx	r3
  400edc:	e7f1      	b.n	400ec2 <rt_assert_handler+0x22>
  400ede:	bf00      	nop
  400ee0:	204039dc 	.word	0x204039dc
  400ee4:	204039e0 	.word	0x204039e0

00400ee8 <init_heap_end>:
  400ee8:	b510      	push	{r4, lr}
  400eea:	4604      	mov	r4, r0
  400eec:	b920      	cbnz	r0, 400ef8 <init_heap_end+0x10>
  400eee:	22dc      	movs	r2, #220	@ 0xdc
  400ef0:	4907      	ldr	r1, [pc, #28]	@ (400f10 <init_heap_end+0x28>)
  400ef2:	4808      	ldr	r0, [pc, #32]	@ (400f14 <init_heap_end+0x2c>)
  400ef4:	f7ff ffd4 	bl	400ea0 <rt_assert_handler>
  400ef8:	4b07      	ldr	r3, [pc, #28]	@ (400f18 <init_heap_end+0x30>)
  400efa:	6023      	str	r3, [r4, #0]
  400efc:	4b07      	ldr	r3, [pc, #28]	@ (400f1c <init_heap_end+0x34>)
  400efe:	681a      	ldr	r2, [r3, #0]
  400f00:	4b07      	ldr	r3, [pc, #28]	@ (400f20 <init_heap_end+0x38>)
  400f02:	3210      	adds	r2, #16
  400f04:	681b      	ldr	r3, [r3, #0]
  400f06:	4413      	add	r3, r2
  400f08:	e9c4 3301 	strd	r3, r3, [r4, #4]
  400f0c:	bd10      	pop	{r4, pc}
  400f0e:	bf00      	nop
  400f10:	00402f1d 	.word	0x00402f1d
  400f14:	004028ac 	.word	0x004028ac
  400f18:	1ea11ea0 	.word	0x1ea11ea0
  400f1c:	204039f4 	.word	0x204039f4
  400f20:	20403a24 	.word	0x20403a24

00400f24 <plug_holes>:
  400f24:	b538      	push	{r3, r4, r5, lr}
  400f26:	4b1f      	ldr	r3, [pc, #124]	@ (400fa4 <plug_holes+0x80>)
  400f28:	4604      	mov	r4, r0
  400f2a:	681b      	ldr	r3, [r3, #0]
  400f2c:	4283      	cmp	r3, r0
  400f2e:	d904      	bls.n	400f3a <plug_holes+0x16>
  400f30:	22aa      	movs	r2, #170	@ 0xaa
  400f32:	491d      	ldr	r1, [pc, #116]	@ (400fa8 <plug_holes+0x84>)
  400f34:	481d      	ldr	r0, [pc, #116]	@ (400fac <plug_holes+0x88>)
  400f36:	f7ff ffb3 	bl	400ea0 <rt_assert_handler>
  400f3a:	4d1d      	ldr	r5, [pc, #116]	@ (400fb0 <plug_holes+0x8c>)
  400f3c:	682b      	ldr	r3, [r5, #0]
  400f3e:	42a3      	cmp	r3, r4
  400f40:	d804      	bhi.n	400f4c <plug_holes+0x28>
  400f42:	22ab      	movs	r2, #171	@ 0xab
  400f44:	4918      	ldr	r1, [pc, #96]	@ (400fa8 <plug_holes+0x84>)
  400f46:	481b      	ldr	r0, [pc, #108]	@ (400fb4 <plug_holes+0x90>)
  400f48:	f7ff ffaa 	bl	400ea0 <rt_assert_handler>
  400f4c:	8863      	ldrh	r3, [r4, #2]
  400f4e:	f5b3 5ff5 	cmp.w	r3, #7840	@ 0x1ea0
  400f52:	d004      	beq.n	400f5e <plug_holes+0x3a>
  400f54:	22ac      	movs	r2, #172	@ 0xac
  400f56:	4914      	ldr	r1, [pc, #80]	@ (400fa8 <plug_holes+0x84>)
  400f58:	4817      	ldr	r0, [pc, #92]	@ (400fb8 <plug_holes+0x94>)
  400f5a:	f7ff ffa1 	bl	400ea0 <rt_assert_handler>
  400f5e:	6863      	ldr	r3, [r4, #4]
  400f60:	429c      	cmp	r4, r3
  400f62:	d00e      	beq.n	400f82 <plug_holes+0x5e>
  400f64:	885a      	ldrh	r2, [r3, #2]
  400f66:	f5b2 5ff5 	cmp.w	r2, #7840	@ 0x1ea0
  400f6a:	d10a      	bne.n	400f82 <plug_holes+0x5e>
  400f6c:	682a      	ldr	r2, [r5, #0]
  400f6e:	429a      	cmp	r2, r3
  400f70:	d007      	beq.n	400f82 <plug_holes+0x5e>
  400f72:	4a12      	ldr	r2, [pc, #72]	@ (400fbc <plug_holes+0x98>)
  400f74:	6811      	ldr	r1, [r2, #0]
  400f76:	4299      	cmp	r1, r3
  400f78:	685b      	ldr	r3, [r3, #4]
  400f7a:	bf08      	it	eq
  400f7c:	6014      	streq	r4, [r2, #0]
  400f7e:	6063      	str	r3, [r4, #4]
  400f80:	609c      	str	r4, [r3, #8]
  400f82:	68a3      	ldr	r3, [r4, #8]
  400f84:	429c      	cmp	r4, r3
  400f86:	d00b      	beq.n	400fa0 <plug_holes+0x7c>
  400f88:	885a      	ldrh	r2, [r3, #2]
  400f8a:	f5b2 5ff5 	cmp.w	r2, #7840	@ 0x1ea0
  400f8e:	d107      	bne.n	400fa0 <plug_holes+0x7c>
  400f90:	4a0a      	ldr	r2, [pc, #40]	@ (400fbc <plug_holes+0x98>)
  400f92:	6811      	ldr	r1, [r2, #0]
  400f94:	42a1      	cmp	r1, r4
  400f96:	bf08      	it	eq
  400f98:	6013      	streq	r3, [r2, #0]
  400f9a:	6862      	ldr	r2, [r4, #4]
  400f9c:	605a      	str	r2, [r3, #4]
  400f9e:	6093      	str	r3, [r2, #8]
  400fa0:	bd38      	pop	{r3, r4, r5, pc}
  400fa2:	bf00      	nop
  400fa4:	20403a24 	.word	0x20403a24
  400fa8:	00402f08 	.word	0x00402f08
  400fac:	00402891 	.word	0x00402891
  400fb0:	20403a20 	.word	0x20403a20
  400fb4:	004028a1 	.word	0x004028a1
  400fb8:	004028b0 	.word	0x004028b0
  400fbc:	20403a1c 	.word	0x20403a1c

00400fc0 <rt_system_heap_init>:
  400fc0:	b570      	push	{r4, r5, r6, lr}
  400fc2:	4605      	mov	r5, r0
  400fc4:	f021 0403 	bic.w	r4, r1, #3
  400fc8:	f001 faa2 	bl	402510 <rt_hw_interrupt_disable>
  400fcc:	4606      	mov	r6, r0
  400fce:	f7ff feed 	bl	400dac <rt_interrupt_get_nest>
  400fd2:	b128      	cbz	r0, 400fe0 <rt_system_heap_init+0x20>
  400fd4:	f44f 728c 	mov.w	r2, #280	@ 0x118
  400fd8:	4916      	ldr	r1, [pc, #88]	@ (401034 <rt_system_heap_init+0x74>)
  400fda:	4817      	ldr	r0, [pc, #92]	@ (401038 <rt_system_heap_init+0x78>)
  400fdc:	f7ff ff60 	bl	400ea0 <rt_assert_handler>
  400fe0:	4630      	mov	r0, r6
  400fe2:	f001 fa99 	bl	402518 <rt_hw_interrupt_enable>
  400fe6:	2c20      	cmp	r4, #32
  400fe8:	d923      	bls.n	401032 <rt_system_heap_init+0x72>
  400fea:	1ceb      	adds	r3, r5, #3
  400fec:	f023 0303 	bic.w	r3, r3, #3
  400ff0:	f1a4 0220 	sub.w	r2, r4, #32
  400ff4:	429a      	cmp	r2, r3
  400ff6:	d31c      	bcc.n	401032 <rt_system_heap_init+0x72>
  400ff8:	1ae4      	subs	r4, r4, r3
  400ffa:	4a10      	ldr	r2, [pc, #64]	@ (40103c <rt_system_heap_init+0x7c>)
  400ffc:	f1a4 0120 	sub.w	r1, r4, #32
  401000:	6011      	str	r1, [r2, #0]
  401002:	4d0f      	ldr	r5, [pc, #60]	@ (401040 <rt_system_heap_init+0x80>)
  401004:	4a0f      	ldr	r2, [pc, #60]	@ (401044 <rt_system_heap_init+0x84>)
  401006:	3c10      	subs	r4, #16
  401008:	1918      	adds	r0, r3, r4
  40100a:	601a      	str	r2, [r3, #0]
  40100c:	e9c3 0301 	strd	r0, r3, [r3, #4]
  401010:	602b      	str	r3, [r5, #0]
  401012:	4b0d      	ldr	r3, [pc, #52]	@ (401048 <rt_system_heap_init+0x88>)
  401014:	6018      	str	r0, [r3, #0]
  401016:	f7ff ff67 	bl	400ee8 <init_heap_end>
  40101a:	2300      	movs	r3, #0
  40101c:	2201      	movs	r2, #1
  40101e:	490b      	ldr	r1, [pc, #44]	@ (40104c <rt_system_heap_init+0x8c>)
  401020:	480b      	ldr	r0, [pc, #44]	@ (401050 <rt_system_heap_init+0x90>)
  401022:	f7ff fd8b 	bl	400b3c <rt_sem_init>
  401026:	682a      	ldr	r2, [r5, #0]
  401028:	4b0a      	ldr	r3, [pc, #40]	@ (401054 <rt_system_heap_init+0x94>)
  40102a:	601a      	str	r2, [r3, #0]
  40102c:	2200      	movs	r2, #0
  40102e:	4b0a      	ldr	r3, [pc, #40]	@ (401058 <rt_system_heap_init+0x98>)
  401030:	601a      	str	r2, [r3, #0]
  401032:	bd70      	pop	{r4, r5, r6, pc}
  401034:	00402f2b 	.word	0x00402f2b
  401038:	00402a35 	.word	0x00402a35
  40103c:	204039f4 	.word	0x204039f4
  401040:	20403a24 	.word	0x20403a24
  401044:	1ea01ea0 	.word	0x1ea01ea0
  401048:	20403a20 	.word	0x20403a20
  40104c:	004028c7 	.word	0x004028c7
  401050:	204039f8 	.word	0x204039f8
  401054:	20403a1c 	.word	0x20403a1c
  401058:	20403a18 	.word	0x20403a18

0040105c <rt_malloc>:
  40105c:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
  401060:	4605      	mov	r5, r0
  401062:	b368      	cbz	r0, 4010c0 <rt_malloc+0x64>
  401064:	f001 fa54 	bl	402510 <rt_hw_interrupt_disable>
  401068:	4604      	mov	r4, r0
  40106a:	f7ff fe9f 	bl	400dac <rt_interrupt_get_nest>
  40106e:	b128      	cbz	r0, 40107c <rt_malloc+0x20>
  401070:	f240 1263 	movw	r2, #355	@ 0x163
  401074:	496c      	ldr	r1, [pc, #432]	@ (401228 <rt_malloc+0x1cc>)
  401076:	486d      	ldr	r0, [pc, #436]	@ (40122c <rt_malloc+0x1d0>)
  401078:	f7ff ff12 	bl	400ea0 <rt_assert_handler>
  40107c:	4f6c      	ldr	r7, [pc, #432]	@ (401230 <rt_malloc+0x1d4>)
  40107e:	4620      	mov	r0, r4
  401080:	f001 fa4a 	bl	402518 <rt_hw_interrupt_enable>
  401084:	3503      	adds	r5, #3
  401086:	683b      	ldr	r3, [r7, #0]
  401088:	f025 0503 	bic.w	r5, r5, #3
  40108c:	42ab      	cmp	r3, r5
  40108e:	d317      	bcc.n	4010c0 <rt_malloc+0x64>
  401090:	f8df 91a0 	ldr.w	r9, [pc, #416]	@ 401234 <rt_malloc+0x1d8>
  401094:	2d0c      	cmp	r5, #12
  401096:	f04f 31ff 	mov.w	r1, #4294967295
  40109a:	4867      	ldr	r0, [pc, #412]	@ (401238 <rt_malloc+0x1dc>)
  40109c:	bf38      	it	cc
  40109e:	250c      	movcc	r5, #12
  4010a0:	f8df 8198 	ldr.w	r8, [pc, #408]	@ 40123c <rt_malloc+0x1e0>
  4010a4:	f7ff fd70 	bl	400b88 <rt_sem_take>
  4010a8:	f8d9 4000 	ldr.w	r4, [r9]
  4010ac:	683b      	ldr	r3, [r7, #0]
  4010ae:	1b5a      	subs	r2, r3, r5
  4010b0:	f8d8 3000 	ldr.w	r3, [r8]
  4010b4:	4413      	add	r3, r2
  4010b6:	429c      	cmp	r4, r3
  4010b8:	d304      	bcc.n	4010c4 <rt_malloc+0x68>
  4010ba:	485f      	ldr	r0, [pc, #380]	@ (401238 <rt_malloc+0x1dc>)
  4010bc:	f7ff fe04 	bl	400cc8 <rt_sem_release>
  4010c0:	2600      	movs	r6, #0
  4010c2:	e091      	b.n	4011e8 <rt_malloc+0x18c>
  4010c4:	8863      	ldrh	r3, [r4, #2]
  4010c6:	f5a3 53f5 	sub.w	r3, r3, #7840	@ 0x1ea0
  4010ca:	b29b      	uxth	r3, r3
  4010cc:	2b01      	cmp	r3, #1
  4010ce:	d808      	bhi.n	4010e2 <rt_malloc+0x86>
  4010d0:	8823      	ldrh	r3, [r4, #0]
  4010d2:	f5b3 5ff5 	cmp.w	r3, #7840	@ 0x1ea0
  4010d6:	d104      	bne.n	4010e2 <rt_malloc+0x86>
  4010d8:	6863      	ldr	r3, [r4, #4]
  4010da:	881b      	ldrh	r3, [r3, #0]
  4010dc:	f5b3 5ff5 	cmp.w	r3, #7840	@ 0x1ea0
  4010e0:	d005      	beq.n	4010ee <rt_malloc+0x92>
  4010e2:	f240 1281 	movw	r2, #385	@ 0x181
  4010e6:	4950      	ldr	r1, [pc, #320]	@ (401228 <rt_malloc+0x1cc>)
  4010e8:	4855      	ldr	r0, [pc, #340]	@ (401240 <rt_malloc+0x1e4>)
  4010ea:	f7ff fed9 	bl	400ea0 <rt_assert_handler>
  4010ee:	8862      	ldrh	r2, [r4, #2]
  4010f0:	6863      	ldr	r3, [r4, #4]
  4010f2:	f5b2 5ff5 	cmp.w	r2, #7840	@ 0x1ea0
  4010f6:	f040 8095 	bne.w	401224 <rt_malloc+0x1c8>
  4010fa:	f104 0610 	add.w	r6, r4, #16
  4010fe:	eba3 0e06 	sub.w	lr, r3, r6
  401102:	45ae      	cmp	lr, r5
  401104:	f0c0 808e 	bcc.w	401224 <rt_malloc+0x1c8>
  401108:	f105 081c 	add.w	r8, r5, #28
  40110c:	494d      	ldr	r1, [pc, #308]	@ (401244 <rt_malloc+0x1e8>)
  40110e:	4a4e      	ldr	r2, [pc, #312]	@ (401248 <rt_malloc+0x1ec>)
  401110:	45c6      	cmp	lr, r8
  401112:	f8d1 c000 	ldr.w	ip, [r1]
  401116:	6810      	ldr	r0, [r2, #0]
  401118:	f8df 8130 	ldr.w	r8, [pc, #304]	@ 40124c <rt_malloc+0x1f0>
  40111c:	f105 0710 	add.w	r7, r5, #16
  401120:	d365      	bcc.n	4011ee <rt_malloc+0x192>
  401122:	4b4b      	ldr	r3, [pc, #300]	@ (401250 <rt_malloc+0x1f4>)
  401124:	eb04 0e07 	add.w	lr, r4, r7
  401128:	51e3      	str	r3, [r4, r7]
  40112a:	6863      	ldr	r3, [r4, #4]
  40112c:	f8d8 a000 	ldr.w	sl, [r8]
  401130:	e9ce 3401 	strd	r3, r4, [lr, #4]
  401134:	f641 63a1 	movw	r3, #7841	@ 0x1ea1
  401138:	f8c4 e004 	str.w	lr, [r4, #4]
  40113c:	8063      	strh	r3, [r4, #2]
  40113e:	f8de 3004 	ldr.w	r3, [lr, #4]
  401142:	4553      	cmp	r3, sl
  401144:	bf18      	it	ne
  401146:	f8c3 e008 	strne.w	lr, [r3, #8]
  40114a:	f10c 0310 	add.w	r3, ip, #16
  40114e:	442b      	add	r3, r5
  401150:	4283      	cmp	r3, r0
  401152:	bf88      	it	hi
  401154:	6013      	strhi	r3, [r2, #0]
  401156:	4a3f      	ldr	r2, [pc, #252]	@ (401254 <rt_malloc+0x1f8>)
  401158:	600b      	str	r3, [r1, #0]
  40115a:	6813      	ldr	r3, [r2, #0]
  40115c:	60e5      	str	r5, [r4, #12]
  40115e:	442b      	add	r3, r5
  401160:	6013      	str	r3, [r2, #0]
  401162:	4a3d      	ldr	r2, [pc, #244]	@ (401258 <rt_malloc+0x1fc>)
  401164:	6811      	ldr	r1, [r2, #0]
  401166:	428b      	cmp	r3, r1
  401168:	bf88      	it	hi
  40116a:	6013      	strhi	r3, [r2, #0]
  40116c:	f44f 53f5 	mov.w	r3, #7840	@ 0x1ea0
  401170:	8023      	strh	r3, [r4, #0]
  401172:	f8d9 3000 	ldr.w	r3, [r9]
  401176:	42a3      	cmp	r3, r4
  401178:	d10d      	bne.n	401196 <rt_malloc+0x13a>
  40117a:	4623      	mov	r3, r4
  40117c:	2200      	movs	r2, #0
  40117e:	f641 6ca1 	movw	ip, #7841	@ 0x1ea1
  401182:	f8d8 0000 	ldr.w	r0, [r8]
  401186:	8859      	ldrh	r1, [r3, #2]
  401188:	4561      	cmp	r1, ip
  40118a:	d03a      	beq.n	401202 <rt_malloc+0x1a6>
  40118c:	b10a      	cbz	r2, 401192 <rt_malloc+0x136>
  40118e:	f8c9 3000 	str.w	r3, [r9]
  401192:	4283      	cmp	r3, r0
  401194:	d13c      	bne.n	401210 <rt_malloc+0x1b4>
  401196:	4b31      	ldr	r3, [pc, #196]	@ (40125c <rt_malloc+0x200>)
  401198:	4827      	ldr	r0, [pc, #156]	@ (401238 <rt_malloc+0x1dc>)
  40119a:	681a      	ldr	r2, [r3, #0]
  40119c:	4427      	add	r7, r4
  40119e:	42a2      	cmp	r2, r4
  4011a0:	bf38      	it	cc
  4011a2:	601c      	strcc	r4, [r3, #0]
  4011a4:	f7ff fd90 	bl	400cc8 <rt_sem_release>
  4011a8:	f8d8 3000 	ldr.w	r3, [r8]
  4011ac:	42bb      	cmp	r3, r7
  4011ae:	d205      	bcs.n	4011bc <rt_malloc+0x160>
  4011b0:	f240 12ed 	movw	r2, #493	@ 0x1ed
  4011b4:	491c      	ldr	r1, [pc, #112]	@ (401228 <rt_malloc+0x1cc>)
  4011b6:	482a      	ldr	r0, [pc, #168]	@ (401260 <rt_malloc+0x204>)
  4011b8:	f7ff fe72 	bl	400ea0 <rt_assert_handler>
  4011bc:	07b2      	lsls	r2, r6, #30
  4011be:	d005      	beq.n	4011cc <rt_malloc+0x170>
  4011c0:	f44f 72f7 	mov.w	r2, #494	@ 0x1ee
  4011c4:	4918      	ldr	r1, [pc, #96]	@ (401228 <rt_malloc+0x1cc>)
  4011c6:	4827      	ldr	r0, [pc, #156]	@ (401264 <rt_malloc+0x208>)
  4011c8:	f7ff fe6a 	bl	400ea0 <rt_assert_handler>
  4011cc:	07a3      	lsls	r3, r4, #30
  4011ce:	d005      	beq.n	4011dc <rt_malloc+0x180>
  4011d0:	f240 12ef 	movw	r2, #495	@ 0x1ef
  4011d4:	4914      	ldr	r1, [pc, #80]	@ (401228 <rt_malloc+0x1cc>)
  4011d6:	4824      	ldr	r0, [pc, #144]	@ (401268 <rt_malloc+0x20c>)
  4011d8:	f7ff fe62 	bl	400ea0 <rt_assert_handler>
  4011dc:	4b23      	ldr	r3, [pc, #140]	@ (40126c <rt_malloc+0x210>)
  4011de:	681b      	ldr	r3, [r3, #0]
  4011e0:	b113      	cbz	r3, 4011e8 <rt_malloc+0x18c>
  4011e2:	4629      	mov	r1, r5
  4011e4:	4630      	mov	r0, r6
  4011e6:	4798      	blx	r3
  4011e8:	4630      	mov	r0, r6
  4011ea:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
  4011ee:	f641 6ea1 	movw	lr, #7841	@ 0x1ea1
  4011f2:	1b1b      	subs	r3, r3, r4
  4011f4:	f8a4 e002 	strh.w	lr, [r4, #2]
  4011f8:	4463      	add	r3, ip
  4011fa:	e7a9      	b.n	401150 <rt_malloc+0xf4>
  4011fc:	2201      	movs	r2, #1
  4011fe:	685b      	ldr	r3, [r3, #4]
  401200:	e7c1      	b.n	401186 <rt_malloc+0x12a>
  401202:	4283      	cmp	r3, r0
  401204:	d1fa      	bne.n	4011fc <rt_malloc+0x1a0>
  401206:	2a00      	cmp	r2, #0
  401208:	d0c5      	beq.n	401196 <rt_malloc+0x13a>
  40120a:	f8c9 3000 	str.w	r3, [r9]
  40120e:	e7c2      	b.n	401196 <rt_malloc+0x13a>
  401210:	f5b1 5ff5 	cmp.w	r1, #7840	@ 0x1ea0
  401214:	d0bf      	beq.n	401196 <rt_malloc+0x13a>
  401216:	f44f 72f2 	mov.w	r2, #484	@ 0x1e4
  40121a:	4903      	ldr	r1, [pc, #12]	@ (401228 <rt_malloc+0x1cc>)
  40121c:	4814      	ldr	r0, [pc, #80]	@ (401270 <rt_malloc+0x214>)
  40121e:	f7ff fe3f 	bl	400ea0 <rt_assert_handler>
  401222:	e7b8      	b.n	401196 <rt_malloc+0x13a>
  401224:	461c      	mov	r4, r3
  401226:	e741      	b.n	4010ac <rt_malloc+0x50>
  401228:	00402f13 	.word	0x00402f13
  40122c:	00402a35 	.word	0x00402a35
  401230:	204039f4 	.word	0x204039f4
  401234:	20403a1c 	.word	0x20403a1c
  401238:	204039f8 	.word	0x204039f8
  40123c:	20403a24 	.word	0x20403a24
  401240:	004028cc 	.word	0x004028cc
  401244:	204039f0 	.word	0x204039f0
  401248:	204039ec 	.word	0x204039ec
  40124c:	20403a20 	.word	0x20403a20
  401250:	1ea01ea0 	.word	0x1ea01ea0
  401254:	204039e8 	.word	0x204039e8
  401258:	204039e4 	.word	0x204039e4
  40125c:	20403a18 	.word	0x20403a18
  401260:	00402978 	.word	0x00402978
  401264:	004029bd 	.word	0x004029bd
  401268:	00402a07 	.word	0x00402a07
  40126c:	20403a2c 	.word	0x20403a2c
  401270:	00402944 	.word	0x00402944

00401274 <rt_free>:
  401274:	b570      	push	{r4, r5, r6, lr}
  401276:	4604      	mov	r4, r0
  401278:	2800      	cmp	r0, #0
  40127a:	f000 808e 	beq.w	40139a <rt_free+0x126>
  40127e:	f001 f947 	bl	402510 <rt_hw_interrupt_disable>
  401282:	4605      	mov	r5, r0
  401284:	f7ff fd92 	bl	400dac <rt_interrupt_get_nest>
  401288:	b128      	cbz	r0, 401296 <rt_free+0x22>
  40128a:	f240 22b2 	movw	r2, #690	@ 0x2b2
  40128e:	4943      	ldr	r1, [pc, #268]	@ (40139c <rt_free+0x128>)
  401290:	4843      	ldr	r0, [pc, #268]	@ (4013a0 <rt_free+0x12c>)
  401292:	f7ff fe05 	bl	400ea0 <rt_assert_handler>
  401296:	4628      	mov	r0, r5
  401298:	f001 f93e 	bl	402518 <rt_hw_interrupt_enable>
  40129c:	07a3      	lsls	r3, r4, #30
  40129e:	d005      	beq.n	4012ac <rt_free+0x38>
  4012a0:	f44f 722d 	mov.w	r2, #692	@ 0x2b4
  4012a4:	493d      	ldr	r1, [pc, #244]	@ (40139c <rt_free+0x128>)
  4012a6:	483f      	ldr	r0, [pc, #252]	@ (4013a4 <rt_free+0x130>)
  4012a8:	f7ff fdfa 	bl	400ea0 <rt_assert_handler>
  4012ac:	4e3e      	ldr	r6, [pc, #248]	@ (4013a8 <rt_free+0x134>)
  4012ae:	6833      	ldr	r3, [r6, #0]
  4012b0:	429c      	cmp	r4, r3
  4012b2:	d303      	bcc.n	4012bc <rt_free+0x48>
  4012b4:	4b3d      	ldr	r3, [pc, #244]	@ (4013ac <rt_free+0x138>)
  4012b6:	681b      	ldr	r3, [r3, #0]
  4012b8:	429c      	cmp	r4, r3
  4012ba:	d305      	bcc.n	4012c8 <rt_free+0x54>
  4012bc:	f240 22b5 	movw	r2, #693	@ 0x2b5
  4012c0:	4936      	ldr	r1, [pc, #216]	@ (40139c <rt_free+0x128>)
  4012c2:	483b      	ldr	r0, [pc, #236]	@ (4013b0 <rt_free+0x13c>)
  4012c4:	f7ff fdec 	bl	400ea0 <rt_assert_handler>
  4012c8:	4b3a      	ldr	r3, [pc, #232]	@ (4013b4 <rt_free+0x140>)
  4012ca:	681b      	ldr	r3, [r3, #0]
  4012cc:	b10b      	cbz	r3, 4012d2 <rt_free+0x5e>
  4012ce:	4620      	mov	r0, r4
  4012d0:	4798      	blx	r3
  4012d2:	6833      	ldr	r3, [r6, #0]
  4012d4:	429c      	cmp	r4, r3
  4012d6:	d360      	bcc.n	40139a <rt_free+0x126>
  4012d8:	4b34      	ldr	r3, [pc, #208]	@ (4013ac <rt_free+0x138>)
  4012da:	681b      	ldr	r3, [r3, #0]
  4012dc:	429c      	cmp	r4, r3
  4012de:	d25c      	bcs.n	40139a <rt_free+0x126>
  4012e0:	f04f 31ff 	mov.w	r1, #4294967295
  4012e4:	4834      	ldr	r0, [pc, #208]	@ (4013b8 <rt_free+0x144>)
  4012e6:	f7ff fc4f 	bl	400b88 <rt_sem_take>
  4012ea:	f641 63a1 	movw	r3, #7841	@ 0x1ea1
  4012ee:	f834 2c0e 	ldrh.w	r2, [r4, #-14]
  4012f2:	f1a4 0510 	sub.w	r5, r4, #16
  4012f6:	429a      	cmp	r2, r3
  4012f8:	d005      	beq.n	401306 <rt_free+0x92>
  4012fa:	f240 22d3 	movw	r2, #723	@ 0x2d3
  4012fe:	4927      	ldr	r1, [pc, #156]	@ (40139c <rt_free+0x128>)
  401300:	482e      	ldr	r0, [pc, #184]	@ (4013bc <rt_free+0x148>)
  401302:	f7ff fdcd 	bl	400ea0 <rt_assert_handler>
  401306:	f834 3c10 	ldrh.w	r3, [r4, #-16]
  40130a:	f5b3 5ff5 	cmp.w	r3, #7840	@ 0x1ea0
  40130e:	d005      	beq.n	40131c <rt_free+0xa8>
  401310:	f44f 7235 	mov.w	r2, #724	@ 0x2d4
  401314:	4921      	ldr	r1, [pc, #132]	@ (40139c <rt_free+0x128>)
  401316:	482a      	ldr	r0, [pc, #168]	@ (4013c0 <rt_free+0x14c>)
  401318:	f7ff fdc2 	bl	400ea0 <rt_assert_handler>
  40131c:	f854 3c0c 	ldr.w	r3, [r4, #-12]
  401320:	881b      	ldrh	r3, [r3, #0]
  401322:	f5b3 5ff5 	cmp.w	r3, #7840	@ 0x1ea0
  401326:	d005      	beq.n	401334 <rt_free+0xc0>
  401328:	f240 22d6 	movw	r2, #726	@ 0x2d6
  40132c:	491b      	ldr	r1, [pc, #108]	@ (40139c <rt_free+0x128>)
  40132e:	4825      	ldr	r0, [pc, #148]	@ (4013c4 <rt_free+0x150>)
  401330:	f7ff fdb6 	bl	400ea0 <rt_assert_handler>
  401334:	f44f 53f5 	mov.w	r3, #7840	@ 0x1ea0
  401338:	f824 3c0e 	strh.w	r3, [r4, #-14]
  40133c:	f824 3c10 	strh.w	r3, [r4, #-16]
  401340:	4b21      	ldr	r3, [pc, #132]	@ (4013c8 <rt_free+0x154>)
  401342:	681a      	ldr	r2, [r3, #0]
  401344:	4295      	cmp	r5, r2
  401346:	4a21      	ldr	r2, [pc, #132]	@ (4013cc <rt_free+0x158>)
  401348:	bf38      	it	cc
  40134a:	601d      	strcc	r5, [r3, #0]
  40134c:	6813      	ldr	r3, [r2, #0]
  40134e:	429d      	cmp	r5, r3
  401350:	d107      	bne.n	401362 <rt_free+0xee>
  401352:	2100      	movs	r1, #0
  401354:	6830      	ldr	r0, [r6, #0]
  401356:	885e      	ldrh	r6, [r3, #2]
  401358:	f5b6 5ff5 	cmp.w	r6, #7840	@ 0x1ea0
  40135c:	d019      	beq.n	401392 <rt_free+0x11e>
  40135e:	b101      	cbz	r1, 401362 <rt_free+0xee>
  401360:	6013      	str	r3, [r2, #0]
  401362:	4a1b      	ldr	r2, [pc, #108]	@ (4013d0 <rt_free+0x15c>)
  401364:	f854 1c0c 	ldr.w	r1, [r4, #-12]
  401368:	6813      	ldr	r3, [r2, #0]
  40136a:	4628      	mov	r0, r5
  40136c:	442b      	add	r3, r5
  40136e:	1a5b      	subs	r3, r3, r1
  401370:	6013      	str	r3, [r2, #0]
  401372:	4a18      	ldr	r2, [pc, #96]	@ (4013d4 <rt_free+0x160>)
  401374:	f854 1c04 	ldr.w	r1, [r4, #-4]
  401378:	6813      	ldr	r3, [r2, #0]
  40137a:	1a5b      	subs	r3, r3, r1
  40137c:	6013      	str	r3, [r2, #0]
  40137e:	f7ff fdd1 	bl	400f24 <plug_holes>
  401382:	e8bd 4070 	ldmia.w	sp!, {r4, r5, r6, lr}
  401386:	480c      	ldr	r0, [pc, #48]	@ (4013b8 <rt_free+0x144>)
  401388:	f7ff bc9e 	b.w	400cc8 <rt_sem_release>
  40138c:	2101      	movs	r1, #1
  40138e:	689b      	ldr	r3, [r3, #8]
  401390:	e7e1      	b.n	401356 <rt_free+0xe2>
  401392:	4298      	cmp	r0, r3
  401394:	d1fa      	bne.n	40138c <rt_free+0x118>
  401396:	2300      	movs	r3, #0
  401398:	e7e2      	b.n	401360 <rt_free+0xec>
  40139a:	bd70      	pop	{r4, r5, r6, pc}
  40139c:	00402f00 	.word	0x00402f00
  4013a0:	00402a35 	.word	0x00402a35
  4013a4:	00402a37 	.word	0x00402a37
  4013a8:	20403a24 	.word	0x20403a24
  4013ac:	20403a20 	.word	0x20403a20
  4013b0:	00402a68 	.word	0x00402a68
  4013b4:	20403a28 	.word	0x20403a28
  4013b8:	204039f8 	.word	0x204039f8
  4013bc:	00402a9c 	.word	0x00402a9c
  4013c0:	00402ab2 	.word	0x00402ab2
  4013c4:	00402acb 	.word	0x00402acb
  4013c8:	20403a1c 	.word	0x20403a1c
  4013cc:	20403a18 	.word	0x20403a18
  4013d0:	204039f0 	.word	0x204039f0
  4013d4:	204039e8 	.word	0x204039e8

004013d8 <rt_object_get_information>:
  4013d8:	2300      	movs	r3, #0
  4013da:	4602      	mov	r2, r0
  4013dc:	4805      	ldr	r0, [pc, #20]	@ (4013f4 <rt_object_get_information+0x1c>)
  4013de:	7801      	ldrb	r1, [r0, #0]
  4013e0:	4291      	cmp	r1, r2
  4013e2:	d005      	beq.n	4013f0 <rt_object_get_information+0x18>
  4013e4:	3301      	adds	r3, #1
  4013e6:	2b09      	cmp	r3, #9
  4013e8:	f100 0010 	add.w	r0, r0, #16
  4013ec:	d1f7      	bne.n	4013de <rt_object_get_information+0x6>
  4013ee:	2000      	movs	r0, #0
  4013f0:	4770      	bx	lr
  4013f2:	bf00      	nop
  4013f4:	204031b4 	.word	0x204031b4

004013f8 <rt_object_init>:
  4013f8:	e92d 43f8 	stmdb	sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
  4013fc:	4604      	mov	r4, r0
  4013fe:	4608      	mov	r0, r1
  401400:	460e      	mov	r6, r1
  401402:	4691      	mov	r9, r2
  401404:	f7ff ffe8 	bl	4013d8 <rt_object_get_information>
  401408:	4605      	mov	r5, r0
  40140a:	b928      	cbnz	r0, 401418 <rt_object_init+0x20>
  40140c:	f240 120f 	movw	r2, #271	@ 0x10f
  401410:	491a      	ldr	r1, [pc, #104]	@ (40147c <rt_object_init+0x84>)
  401412:	481b      	ldr	r0, [pc, #108]	@ (401480 <rt_object_init+0x88>)
  401414:	f7ff fd44 	bl	400ea0 <rt_assert_handler>
  401418:	462f      	mov	r7, r5
  40141a:	f000 f9ff 	bl	40181c <rt_enter_critical>
  40141e:	f857 8f04 	ldr.w	r8, [r7, #4]!
  401422:	4547      	cmp	r7, r8
  401424:	d11c      	bne.n	401460 <rt_object_init+0x68>
  401426:	f066 067f 	orn	r6, r6, #127	@ 0x7f
  40142a:	f000 fa05 	bl	401838 <rt_exit_critical>
  40142e:	2208      	movs	r2, #8
  401430:	4649      	mov	r1, r9
  401432:	4620      	mov	r0, r4
  401434:	7226      	strb	r6, [r4, #8]
  401436:	f7ff fd05 	bl	400e44 <rt_strncpy>
  40143a:	4b12      	ldr	r3, [pc, #72]	@ (401484 <rt_object_init+0x8c>)
  40143c:	681b      	ldr	r3, [r3, #0]
  40143e:	b10b      	cbz	r3, 401444 <rt_object_init+0x4c>
  401440:	4620      	mov	r0, r4
  401442:	4798      	blx	r3
  401444:	f001 f864 	bl	402510 <rt_hw_interrupt_disable>
  401448:	686a      	ldr	r2, [r5, #4]
  40144a:	f104 030c 	add.w	r3, r4, #12
  40144e:	6053      	str	r3, [r2, #4]
  401450:	686a      	ldr	r2, [r5, #4]
  401452:	60e2      	str	r2, [r4, #12]
  401454:	606b      	str	r3, [r5, #4]
  401456:	6127      	str	r7, [r4, #16]
  401458:	e8bd 43f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
  40145c:	f001 b85c 	b.w	402518 <rt_hw_interrupt_enable>
  401460:	f1a8 030c 	sub.w	r3, r8, #12
  401464:	429c      	cmp	r4, r3
  401466:	d105      	bne.n	401474 <rt_object_init+0x7c>
  401468:	f240 121d 	movw	r2, #285	@ 0x11d
  40146c:	4903      	ldr	r1, [pc, #12]	@ (40147c <rt_object_init+0x84>)
  40146e:	4806      	ldr	r0, [pc, #24]	@ (401488 <rt_object_init+0x90>)
  401470:	f7ff fd16 	bl	400ea0 <rt_assert_handler>
  401474:	f8d8 8000 	ldr.w	r8, [r8]
  401478:	e7d3      	b.n	401422 <rt_object_init+0x2a>
  40147a:	bf00      	nop
  40147c:	00402fa1 	.word	0x00402fa1
  401480:	00402aea 	.word	0x00402aea
  401484:	20403a40 	.word	0x20403a40
  401488:	00402b01 	.word	0x00402b01

0040148c <rt_object_detach>:
  40148c:	b510      	push	{r4, lr}
  40148e:	4604      	mov	r4, r0
  401490:	b928      	cbnz	r0, 40149e <rt_object_detach+0x12>
  401492:	f240 1249 	movw	r2, #329	@ 0x149
  401496:	490d      	ldr	r1, [pc, #52]	@ (4014cc <rt_object_detach+0x40>)
  401498:	480d      	ldr	r0, [pc, #52]	@ (4014d0 <rt_object_detach+0x44>)
  40149a:	f7ff fd01 	bl	400ea0 <rt_assert_handler>
  40149e:	4b0d      	ldr	r3, [pc, #52]	@ (4014d4 <rt_object_detach+0x48>)
  4014a0:	681b      	ldr	r3, [r3, #0]
  4014a2:	b10b      	cbz	r3, 4014a8 <rt_object_detach+0x1c>
  4014a4:	4620      	mov	r0, r4
  4014a6:	4798      	blx	r3
  4014a8:	2300      	movs	r3, #0
  4014aa:	7223      	strb	r3, [r4, #8]
  4014ac:	f001 f830 	bl	402510 <rt_hw_interrupt_disable>
  4014b0:	e9d4 1203 	ldrd	r1, r2, [r4, #12]
  4014b4:	604a      	str	r2, [r1, #4]
  4014b6:	68e1      	ldr	r1, [r4, #12]
  4014b8:	f104 030c 	add.w	r3, r4, #12
  4014bc:	6011      	str	r1, [r2, #0]
  4014be:	e9c4 3303 	strd	r3, r3, [r4, #12]
  4014c2:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4014c6:	f001 b827 	b.w	402518 <rt_hw_interrupt_enable>
  4014ca:	bf00      	nop
  4014cc:	00402f90 	.word	0x00402f90
  4014d0:	00402b0f 	.word	0x00402b0f
  4014d4:	20403a3c 	.word	0x20403a3c

004014d8 <rt_object_allocate>:
  4014d8:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  4014da:	4606      	mov	r6, r0
  4014dc:	460f      	mov	r7, r1
  4014de:	f001 f817 	bl	402510 <rt_hw_interrupt_disable>
  4014e2:	4604      	mov	r4, r0
  4014e4:	f7ff fc62 	bl	400dac <rt_interrupt_get_nest>
  4014e8:	b128      	cbz	r0, 4014f6 <rt_object_allocate+0x1e>
  4014ea:	f44f 72b6 	mov.w	r2, #364	@ 0x16c
  4014ee:	491b      	ldr	r1, [pc, #108]	@ (40155c <rt_object_allocate+0x84>)
  4014f0:	481b      	ldr	r0, [pc, #108]	@ (401560 <rt_object_allocate+0x88>)
  4014f2:	f7ff fcd5 	bl	400ea0 <rt_assert_handler>
  4014f6:	4620      	mov	r0, r4
  4014f8:	f001 f80e 	bl	402518 <rt_hw_interrupt_enable>
  4014fc:	4630      	mov	r0, r6
  4014fe:	f7ff ff6b 	bl	4013d8 <rt_object_get_information>
  401502:	4604      	mov	r4, r0
  401504:	b928      	cbnz	r0, 401512 <rt_object_allocate+0x3a>
  401506:	f44f 72b8 	mov.w	r2, #368	@ 0x170
  40150a:	4914      	ldr	r1, [pc, #80]	@ (40155c <rt_object_allocate+0x84>)
  40150c:	4815      	ldr	r0, [pc, #84]	@ (401564 <rt_object_allocate+0x8c>)
  40150e:	f7ff fcc7 	bl	400ea0 <rt_assert_handler>
  401512:	68e0      	ldr	r0, [r4, #12]
  401514:	f7ff fda2 	bl	40105c <rt_malloc>
  401518:	4605      	mov	r5, r0
  40151a:	b1e8      	cbz	r0, 401558 <rt_object_allocate+0x80>
  40151c:	2100      	movs	r1, #0
  40151e:	68e2      	ldr	r2, [r4, #12]
  401520:	f7ff fc5e 	bl	400de0 <rt_memset>
  401524:	2300      	movs	r3, #0
  401526:	2208      	movs	r2, #8
  401528:	726b      	strb	r3, [r5, #9]
  40152a:	4639      	mov	r1, r7
  40152c:	4628      	mov	r0, r5
  40152e:	722e      	strb	r6, [r5, #8]
  401530:	f7ff fc88 	bl	400e44 <rt_strncpy>
  401534:	4b0c      	ldr	r3, [pc, #48]	@ (401568 <rt_object_allocate+0x90>)
  401536:	681b      	ldr	r3, [r3, #0]
  401538:	b10b      	cbz	r3, 40153e <rt_object_allocate+0x66>
  40153a:	4628      	mov	r0, r5
  40153c:	4798      	blx	r3
  40153e:	f000 ffe7 	bl	402510 <rt_hw_interrupt_disable>
  401542:	6862      	ldr	r2, [r4, #4]
  401544:	f105 030c 	add.w	r3, r5, #12
  401548:	6053      	str	r3, [r2, #4]
  40154a:	6862      	ldr	r2, [r4, #4]
  40154c:	60ea      	str	r2, [r5, #12]
  40154e:	f844 3f04 	str.w	r3, [r4, #4]!
  401552:	612c      	str	r4, [r5, #16]
  401554:	f000 ffe0 	bl	402518 <rt_hw_interrupt_enable>
  401558:	4628      	mov	r0, r5
  40155a:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
  40155c:	00402f7d 	.word	0x00402f7d
  401560:	00402a35 	.word	0x00402a35
  401564:	00402aea 	.word	0x00402aea
  401568:	20403a40 	.word	0x20403a40

0040156c <rt_object_delete>:
  40156c:	b510      	push	{r4, lr}
  40156e:	4604      	mov	r4, r0
  401570:	b928      	cbnz	r0, 40157e <rt_object_delete+0x12>
  401572:	f44f 72d5 	mov.w	r2, #426	@ 0x1aa
  401576:	4913      	ldr	r1, [pc, #76]	@ (4015c4 <rt_object_delete+0x58>)
  401578:	4813      	ldr	r0, [pc, #76]	@ (4015c8 <rt_object_delete+0x5c>)
  40157a:	f7ff fc91 	bl	400ea0 <rt_assert_handler>
  40157e:	f994 3008 	ldrsb.w	r3, [r4, #8]
  401582:	2b00      	cmp	r3, #0
  401584:	da05      	bge.n	401592 <rt_object_delete+0x26>
  401586:	f240 12ab 	movw	r2, #427	@ 0x1ab
  40158a:	490e      	ldr	r1, [pc, #56]	@ (4015c4 <rt_object_delete+0x58>)
  40158c:	480f      	ldr	r0, [pc, #60]	@ (4015cc <rt_object_delete+0x60>)
  40158e:	f7ff fc87 	bl	400ea0 <rt_assert_handler>
  401592:	4b0f      	ldr	r3, [pc, #60]	@ (4015d0 <rt_object_delete+0x64>)
  401594:	681b      	ldr	r3, [r3, #0]
  401596:	b10b      	cbz	r3, 40159c <rt_object_delete+0x30>
  401598:	4620      	mov	r0, r4
  40159a:	4798      	blx	r3
  40159c:	2300      	movs	r3, #0
  40159e:	7223      	strb	r3, [r4, #8]
  4015a0:	f000 ffb6 	bl	402510 <rt_hw_interrupt_disable>
  4015a4:	e9d4 1203 	ldrd	r1, r2, [r4, #12]
  4015a8:	604a      	str	r2, [r1, #4]
  4015aa:	68e1      	ldr	r1, [r4, #12]
  4015ac:	f104 030c 	add.w	r3, r4, #12
  4015b0:	6011      	str	r1, [r2, #0]
  4015b2:	e9c4 3303 	strd	r3, r3, [r4, #12]
  4015b6:	f000 ffaf 	bl	402518 <rt_hw_interrupt_enable>
  4015ba:	4620      	mov	r0, r4
  4015bc:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4015c0:	f7ff be58 	b.w	401274 <rt_free>
  4015c4:	00402f6c 	.word	0x00402f6c
  4015c8:	00402b0f 	.word	0x00402b0f
  4015cc:	00402b21 	.word	0x00402b21
  4015d0:	20403a3c 	.word	0x20403a3c

004015d4 <rt_object_is_systemobject>:
  4015d4:	b510      	push	{r4, lr}
  4015d6:	4604      	mov	r4, r0
  4015d8:	b928      	cbnz	r0, 4015e6 <rt_object_is_systemobject+0x12>
  4015da:	f44f 72e6 	mov.w	r2, #460	@ 0x1cc
  4015de:	4904      	ldr	r1, [pc, #16]	@ (4015f0 <rt_object_is_systemobject+0x1c>)
  4015e0:	4804      	ldr	r0, [pc, #16]	@ (4015f4 <rt_object_is_systemobject+0x20>)
  4015e2:	f7ff fc5d 	bl	400ea0 <rt_assert_handler>
  4015e6:	f994 0008 	ldrsb.w	r0, [r4, #8]
  4015ea:	0fc0      	lsrs	r0, r0, #31
  4015ec:	bd10      	pop	{r4, pc}
  4015ee:	bf00      	nop
  4015f0:	00402f52 	.word	0x00402f52
  4015f4:	00402b0f 	.word	0x00402b0f

004015f8 <rt_object_get_type>:
  4015f8:	b510      	push	{r4, lr}
  4015fa:	4604      	mov	r4, r0
  4015fc:	b928      	cbnz	r0, 40160a <rt_object_get_type+0x12>
  4015fe:	f240 12df 	movw	r2, #479	@ 0x1df
  401602:	4904      	ldr	r1, [pc, #16]	@ (401614 <rt_object_get_type+0x1c>)
  401604:	4804      	ldr	r0, [pc, #16]	@ (401618 <rt_object_get_type+0x20>)
  401606:	f7ff fc4b 	bl	400ea0 <rt_assert_handler>
  40160a:	7a20      	ldrb	r0, [r4, #8]
  40160c:	f000 007f 	and.w	r0, r0, #127	@ 0x7f
  401610:	bd10      	pop	{r4, pc}
  401612:	bf00      	nop
  401614:	00402f3f 	.word	0x00402f3f
  401618:	00402b0f 	.word	0x00402b0f

0040161c <_rt_scheduler_stack_check>:
  40161c:	b510      	push	{r4, lr}
  40161e:	4604      	mov	r4, r0
  401620:	b920      	cbnz	r0, 40162c <_rt_scheduler_stack_check+0x10>
  401622:	225c      	movs	r2, #92	@ 0x5c
  401624:	4909      	ldr	r1, [pc, #36]	@ (40164c <_rt_scheduler_stack_check+0x30>)
  401626:	480a      	ldr	r0, [pc, #40]	@ (401650 <_rt_scheduler_stack_check+0x34>)
  401628:	f7ff fc3a 	bl	400ea0 <rt_assert_handler>
  40162c:	6aa3      	ldr	r3, [r4, #40]	@ 0x28
  40162e:	781a      	ldrb	r2, [r3, #0]
  401630:	2a23      	cmp	r2, #35	@ 0x23
  401632:	d106      	bne.n	401642 <_rt_scheduler_stack_check+0x26>
  401634:	69e2      	ldr	r2, [r4, #28]
  401636:	429a      	cmp	r2, r3
  401638:	d903      	bls.n	401642 <_rt_scheduler_stack_check+0x26>
  40163a:	6ae1      	ldr	r1, [r4, #44]	@ 0x2c
  40163c:	440b      	add	r3, r1
  40163e:	429a      	cmp	r2, r3
  401640:	d903      	bls.n	40164a <_rt_scheduler_stack_check+0x2e>
  401642:	f000 ff65 	bl	402510 <rt_hw_interrupt_disable>
  401646:	b100      	cbz	r0, 40164a <_rt_scheduler_stack_check+0x2e>
  401648:	e7fe      	b.n	401648 <_rt_scheduler_stack_check+0x2c>
  40164a:	bd10      	pop	{r4, pc}
  40164c:	00402fe4 	.word	0x00402fe4
  401650:	00402b4a 	.word	0x00402b4a

00401654 <rt_system_scheduler_init>:
  401654:	2300      	movs	r3, #0
  401656:	4a0b      	ldr	r2, [pc, #44]	@ (401684 <rt_system_scheduler_init+0x30>)
  401658:	8013      	strh	r3, [r2, #0]
  40165a:	4a0b      	ldr	r2, [pc, #44]	@ (401688 <rt_system_scheduler_init+0x34>)
  40165c:	3301      	adds	r3, #1
  40165e:	2b20      	cmp	r3, #32
  401660:	e9c2 2200 	strd	r2, r2, [r2]
  401664:	f102 0208 	add.w	r2, r2, #8
  401668:	d1f8      	bne.n	40165c <rt_system_scheduler_init+0x8>
  40166a:	221f      	movs	r2, #31
  40166c:	4b07      	ldr	r3, [pc, #28]	@ (40168c <rt_system_scheduler_init+0x38>)
  40166e:	701a      	strb	r2, [r3, #0]
  401670:	2300      	movs	r3, #0
  401672:	4a07      	ldr	r2, [pc, #28]	@ (401690 <rt_system_scheduler_init+0x3c>)
  401674:	6013      	str	r3, [r2, #0]
  401676:	4a07      	ldr	r2, [pc, #28]	@ (401694 <rt_system_scheduler_init+0x40>)
  401678:	6013      	str	r3, [r2, #0]
  40167a:	4b07      	ldr	r3, [pc, #28]	@ (401698 <rt_system_scheduler_init+0x44>)
  40167c:	e9c3 3300 	strd	r3, r3, [r3]
  401680:	4770      	bx	lr
  401682:	bf00      	nop
  401684:	20403b5c 	.word	0x20403b5c
  401688:	20403a5c 	.word	0x20403a5c
  40168c:	20403a54 	.word	0x20403a54
  401690:	20403a58 	.word	0x20403a58
  401694:	20403a50 	.word	0x20403a50
  401698:	20403a48 	.word	0x20403a48

0040169c <rt_system_scheduler_start>:
  40169c:	b508      	push	{r3, lr}
  40169e:	4b08      	ldr	r3, [pc, #32]	@ (4016c0 <rt_system_scheduler_start+0x24>)
  4016a0:	6818      	ldr	r0, [r3, #0]
  4016a2:	f7ff fbd9 	bl	400e58 <__rt_ffs>
  4016a6:	4b07      	ldr	r3, [pc, #28]	@ (4016c4 <rt_system_scheduler_start+0x28>)
  4016a8:	3801      	subs	r0, #1
  4016aa:	f853 0030 	ldr.w	r0, [r3, r0, lsl #3]
  4016ae:	4b06      	ldr	r3, [pc, #24]	@ (4016c8 <rt_system_scheduler_start+0x2c>)
  4016b0:	f1a0 0214 	sub.w	r2, r0, #20
  4016b4:	601a      	str	r2, [r3, #0]
  4016b6:	3008      	adds	r0, #8
  4016b8:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  4016bc:	f000 bf6e 	b.w	40259c <rt_hw_context_switch_to>
  4016c0:	20403a50 	.word	0x20403a50
  4016c4:	20403a5c 	.word	0x20403a5c
  4016c8:	20403a58 	.word	0x20403a58

004016cc <rt_schedule>:
  4016cc:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  4016ce:	f000 ff1f 	bl	402510 <rt_hw_interrupt_disable>
  4016d2:	4b1a      	ldr	r3, [pc, #104]	@ (40173c <rt_schedule+0x70>)
  4016d4:	4606      	mov	r6, r0
  4016d6:	f9b3 3000 	ldrsh.w	r3, [r3]
  4016da:	bb33      	cbnz	r3, 40172a <rt_schedule+0x5e>
  4016dc:	4b18      	ldr	r3, [pc, #96]	@ (401740 <rt_schedule+0x74>)
  4016de:	6818      	ldr	r0, [r3, #0]
  4016e0:	b318      	cbz	r0, 40172a <rt_schedule+0x5e>
  4016e2:	f7ff fbb9 	bl	400e58 <__rt_ffs>
  4016e6:	4b17      	ldr	r3, [pc, #92]	@ (401744 <rt_schedule+0x78>)
  4016e8:	3801      	subs	r0, #1
  4016ea:	f853 5030 	ldr.w	r5, [r3, r0, lsl #3]
  4016ee:	4b16      	ldr	r3, [pc, #88]	@ (401748 <rt_schedule+0x7c>)
  4016f0:	f1a5 0714 	sub.w	r7, r5, #20
  4016f4:	681c      	ldr	r4, [r3, #0]
  4016f6:	42bc      	cmp	r4, r7
  4016f8:	d017      	beq.n	40172a <rt_schedule+0x5e>
  4016fa:	601f      	str	r7, [r3, #0]
  4016fc:	4b13      	ldr	r3, [pc, #76]	@ (40174c <rt_schedule+0x80>)
  4016fe:	4a14      	ldr	r2, [pc, #80]	@ (401750 <rt_schedule+0x84>)
  401700:	681b      	ldr	r3, [r3, #0]
  401702:	7010      	strb	r0, [r2, #0]
  401704:	b113      	cbz	r3, 40170c <rt_schedule+0x40>
  401706:	4639      	mov	r1, r7
  401708:	4620      	mov	r0, r4
  40170a:	4798      	blx	r3
  40170c:	4620      	mov	r0, r4
  40170e:	f7ff ff85 	bl	40161c <_rt_scheduler_stack_check>
  401712:	4638      	mov	r0, r7
  401714:	f7ff ff82 	bl	40161c <_rt_scheduler_stack_check>
  401718:	4b0e      	ldr	r3, [pc, #56]	@ (401754 <rt_schedule+0x88>)
  40171a:	f105 0108 	add.w	r1, r5, #8
  40171e:	781b      	ldrb	r3, [r3, #0]
  401720:	f104 001c 	add.w	r0, r4, #28
  401724:	b933      	cbnz	r3, 401734 <rt_schedule+0x68>
  401726:	f000 fefa 	bl	40251e <rt_hw_context_switch>
  40172a:	4630      	mov	r0, r6
  40172c:	e8bd 40f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, lr}
  401730:	f000 bef2 	b.w	402518 <rt_hw_interrupt_enable>
  401734:	f000 fef3 	bl	40251e <rt_hw_context_switch>
  401738:	e7f7      	b.n	40172a <rt_schedule+0x5e>
  40173a:	bf00      	nop
  40173c:	20403b5c 	.word	0x20403b5c
  401740:	20403a50 	.word	0x20403a50
  401744:	20403a5c 	.word	0x20403a5c
  401748:	20403a58 	.word	0x20403a58
  40174c:	20403a44 	.word	0x20403a44
  401750:	20403a54 	.word	0x20403a54
  401754:	204039d0 	.word	0x204039d0

00401758 <rt_schedule_insert_thread>:
  401758:	b510      	push	{r4, lr}
  40175a:	4604      	mov	r4, r0
  40175c:	b928      	cbnz	r0, 40176a <rt_schedule_insert_thread+0x12>
  40175e:	f44f 729a 	mov.w	r2, #308	@ 0x134
  401762:	4912      	ldr	r1, [pc, #72]	@ (4017ac <rt_schedule_insert_thread+0x54>)
  401764:	4812      	ldr	r0, [pc, #72]	@ (4017b0 <rt_schedule_insert_thread+0x58>)
  401766:	f7ff fb9b 	bl	400ea0 <rt_assert_handler>
  40176a:	f000 fed1 	bl	402510 <rt_hw_interrupt_disable>
  40176e:	f894 3034 	ldrb.w	r3, [r4, #52]	@ 0x34
  401772:	f894 1035 	ldrb.w	r1, [r4, #53]	@ 0x35
  401776:	f023 030f 	bic.w	r3, r3, #15
  40177a:	f043 0301 	orr.w	r3, r3, #1
  40177e:	f884 3034 	strb.w	r3, [r4, #52]	@ 0x34
  401782:	4b0c      	ldr	r3, [pc, #48]	@ (4017b4 <rt_schedule_insert_thread+0x5c>)
  401784:	f104 0214 	add.w	r2, r4, #20
  401788:	eb03 03c1 	add.w	r3, r3, r1, lsl #3
  40178c:	6859      	ldr	r1, [r3, #4]
  40178e:	600a      	str	r2, [r1, #0]
  401790:	6859      	ldr	r1, [r3, #4]
  401792:	61a1      	str	r1, [r4, #24]
  401794:	605a      	str	r2, [r3, #4]
  401796:	4a08      	ldr	r2, [pc, #32]	@ (4017b8 <rt_schedule_insert_thread+0x60>)
  401798:	6163      	str	r3, [r4, #20]
  40179a:	6811      	ldr	r1, [r2, #0]
  40179c:	6ba3      	ldr	r3, [r4, #56]	@ 0x38
  40179e:	430b      	orrs	r3, r1
  4017a0:	6013      	str	r3, [r2, #0]
  4017a2:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4017a6:	f000 beb7 	b.w	402518 <rt_hw_interrupt_enable>
  4017aa:	bf00      	nop
  4017ac:	00402fca 	.word	0x00402fca
  4017b0:	00402b4a 	.word	0x00402b4a
  4017b4:	20403a5c 	.word	0x20403a5c
  4017b8:	20403a50 	.word	0x20403a50

004017bc <rt_schedule_remove_thread>:
  4017bc:	b510      	push	{r4, lr}
  4017be:	4604      	mov	r4, r0
  4017c0:	b928      	cbnz	r0, 4017ce <rt_schedule_remove_thread+0x12>
  4017c2:	f44f 72b1 	mov.w	r2, #354	@ 0x162
  4017c6:	4911      	ldr	r1, [pc, #68]	@ (40180c <rt_schedule_remove_thread+0x50>)
  4017c8:	4811      	ldr	r0, [pc, #68]	@ (401810 <rt_schedule_remove_thread+0x54>)
  4017ca:	f7ff fb69 	bl	400ea0 <rt_assert_handler>
  4017ce:	f000 fe9f 	bl	402510 <rt_hw_interrupt_disable>
  4017d2:	e9d4 1205 	ldrd	r1, r2, [r4, #20]
  4017d6:	604a      	str	r2, [r1, #4]
  4017d8:	6961      	ldr	r1, [r4, #20]
  4017da:	f104 0314 	add.w	r3, r4, #20
  4017de:	6011      	str	r1, [r2, #0]
  4017e0:	e9c4 3305 	strd	r3, r3, [r4, #20]
  4017e4:	f894 2035 	ldrb.w	r2, [r4, #53]	@ 0x35
  4017e8:	4b0a      	ldr	r3, [pc, #40]	@ (401814 <rt_schedule_remove_thread+0x58>)
  4017ea:	eb03 01c2 	add.w	r1, r3, r2, lsl #3
  4017ee:	f853 3032 	ldr.w	r3, [r3, r2, lsl #3]
  4017f2:	428b      	cmp	r3, r1
  4017f4:	d105      	bne.n	401802 <rt_schedule_remove_thread+0x46>
  4017f6:	4a08      	ldr	r2, [pc, #32]	@ (401818 <rt_schedule_remove_thread+0x5c>)
  4017f8:	6ba1      	ldr	r1, [r4, #56]	@ 0x38
  4017fa:	6813      	ldr	r3, [r2, #0]
  4017fc:	ea23 0301 	bic.w	r3, r3, r1
  401800:	6013      	str	r3, [r2, #0]
  401802:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  401806:	f000 be87 	b.w	402518 <rt_hw_interrupt_enable>
  40180a:	bf00      	nop
  40180c:	00402fb0 	.word	0x00402fb0
  401810:	00402b4a 	.word	0x00402b4a
  401814:	20403a5c 	.word	0x20403a5c
  401818:	20403a50 	.word	0x20403a50

0040181c <rt_enter_critical>:
  40181c:	b508      	push	{r3, lr}
  40181e:	f000 fe77 	bl	402510 <rt_hw_interrupt_disable>
  401822:	4a04      	ldr	r2, [pc, #16]	@ (401834 <rt_enter_critical+0x18>)
  401824:	8813      	ldrh	r3, [r2, #0]
  401826:	3301      	adds	r3, #1
  401828:	8013      	strh	r3, [r2, #0]
  40182a:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  40182e:	f000 be73 	b.w	402518 <rt_hw_interrupt_enable>
  401832:	bf00      	nop
  401834:	20403b5c 	.word	0x20403b5c

00401838 <rt_exit_critical>:
  401838:	b508      	push	{r3, lr}
  40183a:	f000 fe69 	bl	402510 <rt_hw_interrupt_disable>
  40183e:	4a0b      	ldr	r2, [pc, #44]	@ (40186c <rt_exit_critical+0x34>)
  401840:	8813      	ldrh	r3, [r2, #0]
  401842:	3b01      	subs	r3, #1
  401844:	b21b      	sxth	r3, r3
  401846:	2b00      	cmp	r3, #0
  401848:	8013      	strh	r3, [r2, #0]
  40184a:	dc0a      	bgt.n	401862 <rt_exit_critical+0x2a>
  40184c:	2300      	movs	r3, #0
  40184e:	8013      	strh	r3, [r2, #0]
  401850:	f000 fe62 	bl	402518 <rt_hw_interrupt_enable>
  401854:	4b06      	ldr	r3, [pc, #24]	@ (401870 <rt_exit_critical+0x38>)
  401856:	681b      	ldr	r3, [r3, #0]
  401858:	b13b      	cbz	r3, 40186a <rt_exit_critical+0x32>
  40185a:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  40185e:	f7ff bf35 	b.w	4016cc <rt_schedule>
  401862:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
  401866:	f000 be57 	b.w	402518 <rt_hw_interrupt_enable>
  40186a:	bd08      	pop	{r3, pc}
  40186c:	20403b5c 	.word	0x20403b5c
  401870:	20403a58 	.word	0x20403a58

00401874 <rt_critical_level>:
  401874:	4b01      	ldr	r3, [pc, #4]	@ (40187c <rt_critical_level+0x8>)
  401876:	8818      	ldrh	r0, [r3, #0]
  401878:	4770      	bx	lr
  40187a:	bf00      	nop
  40187c:	20403b5c 	.word	0x20403b5c

00401880 <rt_thread_timeout>:
  401880:	b510      	push	{r4, lr}
  401882:	4604      	mov	r4, r0
  401884:	b928      	cbnz	r0, 401892 <rt_thread_timeout+0x12>
  401886:	f44f 723d 	mov.w	r2, #756	@ 0x2f4
  40188a:	4917      	ldr	r1, [pc, #92]	@ (4018e8 <rt_thread_timeout+0x68>)
  40188c:	4817      	ldr	r0, [pc, #92]	@ (4018ec <rt_thread_timeout+0x6c>)
  40188e:	f7ff fb07 	bl	400ea0 <rt_assert_handler>
  401892:	f894 3034 	ldrb.w	r3, [r4, #52]	@ 0x34
  401896:	f003 030f 	and.w	r3, r3, #15
  40189a:	2b02      	cmp	r3, #2
  40189c:	d005      	beq.n	4018aa <rt_thread_timeout+0x2a>
  40189e:	f240 22f5 	movw	r2, #757	@ 0x2f5
  4018a2:	4911      	ldr	r1, [pc, #68]	@ (4018e8 <rt_thread_timeout+0x68>)
  4018a4:	4812      	ldr	r0, [pc, #72]	@ (4018f0 <rt_thread_timeout+0x70>)
  4018a6:	f7ff fafb 	bl	400ea0 <rt_assert_handler>
  4018aa:	4620      	mov	r0, r4
  4018ac:	f7ff fea4 	bl	4015f8 <rt_object_get_type>
  4018b0:	2801      	cmp	r0, #1
  4018b2:	d005      	beq.n	4018c0 <rt_thread_timeout+0x40>
  4018b4:	f240 22f6 	movw	r2, #758	@ 0x2f6
  4018b8:	490b      	ldr	r1, [pc, #44]	@ (4018e8 <rt_thread_timeout+0x68>)
  4018ba:	480e      	ldr	r0, [pc, #56]	@ (4018f4 <rt_thread_timeout+0x74>)
  4018bc:	f7ff faf0 	bl	400ea0 <rt_assert_handler>
  4018c0:	e9d4 1205 	ldrd	r1, r2, [r4, #20]
  4018c4:	f06f 0301 	mvn.w	r3, #1
  4018c8:	6323      	str	r3, [r4, #48]	@ 0x30
  4018ca:	604a      	str	r2, [r1, #4]
  4018cc:	6961      	ldr	r1, [r4, #20]
  4018ce:	f104 0314 	add.w	r3, r4, #20
  4018d2:	4620      	mov	r0, r4
  4018d4:	6011      	str	r1, [r2, #0]
  4018d6:	e9c4 3305 	strd	r3, r3, [r4, #20]
  4018da:	f7ff ff3d 	bl	401758 <rt_schedule_insert_thread>
  4018de:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4018e2:	f7ff bef3 	b.w	4016cc <rt_schedule>
  4018e6:	bf00      	nop
  4018e8:	00402ffe 	.word	0x00402ffe
  4018ec:	00402b4a 	.word	0x00402b4a
  4018f0:	00402b5c 	.word	0x00402b5c
  4018f4:	00402b96 	.word	0x00402b96

004018f8 <rt_thread_exit>:
  4018f8:	b538      	push	{r3, r4, r5, lr}
  4018fa:	4b14      	ldr	r3, [pc, #80]	@ (40194c <rt_thread_exit+0x54>)
  4018fc:	681c      	ldr	r4, [r3, #0]
  4018fe:	f000 fe07 	bl	402510 <rt_hw_interrupt_disable>
  401902:	4605      	mov	r5, r0
  401904:	4620      	mov	r0, r4
  401906:	f7ff ff59 	bl	4017bc <rt_schedule_remove_thread>
  40190a:	2304      	movs	r3, #4
  40190c:	f104 004c 	add.w	r0, r4, #76	@ 0x4c
  401910:	f884 3034 	strb.w	r3, [r4, #52]	@ 0x34
  401914:	f000 fb18 	bl	401f48 <rt_timer_detach>
  401918:	4620      	mov	r0, r4
  40191a:	f7ff fe5b 	bl	4015d4 <rt_object_is_systemobject>
  40191e:	2801      	cmp	r0, #1
  401920:	d10b      	bne.n	40193a <rt_thread_exit+0x42>
  401922:	6fe3      	ldr	r3, [r4, #124]	@ 0x7c
  401924:	b94b      	cbnz	r3, 40193a <rt_thread_exit+0x42>
  401926:	4620      	mov	r0, r4
  401928:	f7ff fdb0 	bl	40148c <rt_object_detach>
  40192c:	4628      	mov	r0, r5
  40192e:	f000 fdf3 	bl	402518 <rt_hw_interrupt_enable>
  401932:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
  401936:	f7ff bec9 	b.w	4016cc <rt_schedule>
  40193a:	4b05      	ldr	r3, [pc, #20]	@ (401950 <rt_thread_exit+0x58>)
  40193c:	f104 0214 	add.w	r2, r4, #20
  401940:	6819      	ldr	r1, [r3, #0]
  401942:	601a      	str	r2, [r3, #0]
  401944:	604a      	str	r2, [r1, #4]
  401946:	6161      	str	r1, [r4, #20]
  401948:	61a3      	str	r3, [r4, #24]
  40194a:	e7ef      	b.n	40192c <rt_thread_exit+0x34>
  40194c:	20403a58 	.word	0x20403a58
  401950:	20403a48 	.word	0x20403a48

00401954 <rt_thread_inited_sethook>:
  401954:	4b01      	ldr	r3, [pc, #4]	@ (40195c <rt_thread_inited_sethook+0x8>)
  401956:	6018      	str	r0, [r3, #0]
  401958:	4770      	bx	lr
  40195a:	bf00      	nop
  40195c:	20403b60 	.word	0x20403b60

00401960 <rt_thread_self>:
  401960:	4b01      	ldr	r3, [pc, #4]	@ (401968 <rt_thread_self+0x8>)
  401962:	6818      	ldr	r0, [r3, #0]
  401964:	4770      	bx	lr
  401966:	bf00      	nop
  401968:	20403a58 	.word	0x20403a58

0040196c <rt_thread_delete>:
  40196c:	b510      	push	{r4, lr}
  40196e:	4604      	mov	r4, r0
  401970:	b928      	cbnz	r0, 40197e <rt_thread_delete+0x12>
  401972:	f240 12a7 	movw	r2, #423	@ 0x1a7
  401976:	491a      	ldr	r1, [pc, #104]	@ (4019e0 <rt_thread_delete+0x74>)
  401978:	481a      	ldr	r0, [pc, #104]	@ (4019e4 <rt_thread_delete+0x78>)
  40197a:	f7ff fa91 	bl	400ea0 <rt_assert_handler>
  40197e:	4620      	mov	r0, r4
  401980:	f7ff fe3a 	bl	4015f8 <rt_object_get_type>
  401984:	2801      	cmp	r0, #1
  401986:	d005      	beq.n	401994 <rt_thread_delete+0x28>
  401988:	f44f 72d4 	mov.w	r2, #424	@ 0x1a8
  40198c:	4914      	ldr	r1, [pc, #80]	@ (4019e0 <rt_thread_delete+0x74>)
  40198e:	4816      	ldr	r0, [pc, #88]	@ (4019e8 <rt_thread_delete+0x7c>)
  401990:	f7ff fa86 	bl	400ea0 <rt_assert_handler>
  401994:	4620      	mov	r0, r4
  401996:	f7ff fe1d 	bl	4015d4 <rt_object_is_systemobject>
  40199a:	b128      	cbz	r0, 4019a8 <rt_thread_delete+0x3c>
  40199c:	f240 12a9 	movw	r2, #425	@ 0x1a9
  4019a0:	490f      	ldr	r1, [pc, #60]	@ (4019e0 <rt_thread_delete+0x74>)
  4019a2:	4812      	ldr	r0, [pc, #72]	@ (4019ec <rt_thread_delete+0x80>)
  4019a4:	f7ff fa7c 	bl	400ea0 <rt_assert_handler>
  4019a8:	f894 3034 	ldrb.w	r3, [r4, #52]	@ 0x34
  4019ac:	071b      	lsls	r3, r3, #28
  4019ae:	d002      	beq.n	4019b6 <rt_thread_delete+0x4a>
  4019b0:	4620      	mov	r0, r4
  4019b2:	f7ff ff03 	bl	4017bc <rt_schedule_remove_thread>
  4019b6:	f104 004c 	add.w	r0, r4, #76	@ 0x4c
  4019ba:	f000 fac5 	bl	401f48 <rt_timer_detach>
  4019be:	2304      	movs	r3, #4
  4019c0:	f884 3034 	strb.w	r3, [r4, #52]	@ 0x34
  4019c4:	f000 fda4 	bl	402510 <rt_hw_interrupt_disable>
  4019c8:	4b09      	ldr	r3, [pc, #36]	@ (4019f0 <rt_thread_delete+0x84>)
  4019ca:	f104 0214 	add.w	r2, r4, #20
  4019ce:	6819      	ldr	r1, [r3, #0]
  4019d0:	601a      	str	r2, [r3, #0]
  4019d2:	604a      	str	r2, [r1, #4]
  4019d4:	6161      	str	r1, [r4, #20]
  4019d6:	61a3      	str	r3, [r4, #24]
  4019d8:	f000 fd9e 	bl	402518 <rt_hw_interrupt_enable>
  4019dc:	2000      	movs	r0, #0
  4019de:	bd10      	pop	{r4, pc}
  4019e0:	00403055 	.word	0x00403055
  4019e4:	00402b4a 	.word	0x00402b4a
  4019e8:	00402b96 	.word	0x00402b96
  4019ec:	00402bd8 	.word	0x00402bd8
  4019f0:	20403a48 	.word	0x20403a48

004019f4 <rt_thread_yield>:
  4019f4:	b538      	push	{r3, r4, r5, lr}
  4019f6:	f000 fd8b 	bl	402510 <rt_hw_interrupt_disable>
  4019fa:	4b14      	ldr	r3, [pc, #80]	@ (401a4c <rt_thread_yield+0x58>)
  4019fc:	4602      	mov	r2, r0
  4019fe:	681b      	ldr	r3, [r3, #0]
  401a00:	f893 1034 	ldrb.w	r1, [r3, #52]	@ 0x34
  401a04:	f001 010f 	and.w	r1, r1, #15
  401a08:	2901      	cmp	r1, #1
  401a0a:	d11b      	bne.n	401a44 <rt_thread_yield+0x50>
  401a0c:	e9d3 5405 	ldrd	r5, r4, [r3, #20]
  401a10:	42a5      	cmp	r5, r4
  401a12:	d017      	beq.n	401a44 <rt_thread_yield+0x50>
  401a14:	606c      	str	r4, [r5, #4]
  401a16:	695a      	ldr	r2, [r3, #20]
  401a18:	f103 0114 	add.w	r1, r3, #20
  401a1c:	6022      	str	r2, [r4, #0]
  401a1e:	f893 4035 	ldrb.w	r4, [r3, #53]	@ 0x35
  401a22:	e9c3 1105 	strd	r1, r1, [r3, #20]
  401a26:	4a0a      	ldr	r2, [pc, #40]	@ (401a50 <rt_thread_yield+0x5c>)
  401a28:	eb02 02c4 	add.w	r2, r2, r4, lsl #3
  401a2c:	6854      	ldr	r4, [r2, #4]
  401a2e:	6021      	str	r1, [r4, #0]
  401a30:	6854      	ldr	r4, [r2, #4]
  401a32:	619c      	str	r4, [r3, #24]
  401a34:	6051      	str	r1, [r2, #4]
  401a36:	615a      	str	r2, [r3, #20]
  401a38:	f000 fd6e 	bl	402518 <rt_hw_interrupt_enable>
  401a3c:	f7ff fe46 	bl	4016cc <rt_schedule>
  401a40:	2000      	movs	r0, #0
  401a42:	bd38      	pop	{r3, r4, r5, pc}
  401a44:	4610      	mov	r0, r2
  401a46:	f000 fd67 	bl	402518 <rt_hw_interrupt_enable>
  401a4a:	e7f9      	b.n	401a40 <rt_thread_yield+0x4c>
  401a4c:	20403a58 	.word	0x20403a58
  401a50:	20403a5c 	.word	0x20403a5c

00401a54 <rt_thread_suspend>:
  401a54:	b538      	push	{r3, r4, r5, lr}
  401a56:	4604      	mov	r4, r0
  401a58:	b928      	cbnz	r0, 401a66 <rt_thread_suspend+0x12>
  401a5a:	f240 2299 	movw	r2, #665	@ 0x299
  401a5e:	491f      	ldr	r1, [pc, #124]	@ (401adc <rt_thread_suspend+0x88>)
  401a60:	481f      	ldr	r0, [pc, #124]	@ (401ae0 <rt_thread_suspend+0x8c>)
  401a62:	f7ff fa1d 	bl	400ea0 <rt_assert_handler>
  401a66:	4620      	mov	r0, r4
  401a68:	f7ff fdc6 	bl	4015f8 <rt_object_get_type>
  401a6c:	2801      	cmp	r0, #1
  401a6e:	d005      	beq.n	401a7c <rt_thread_suspend+0x28>
  401a70:	f240 229a 	movw	r2, #666	@ 0x29a
  401a74:	4919      	ldr	r1, [pc, #100]	@ (401adc <rt_thread_suspend+0x88>)
  401a76:	481b      	ldr	r0, [pc, #108]	@ (401ae4 <rt_thread_suspend+0x90>)
  401a78:	f7ff fa12 	bl	400ea0 <rt_assert_handler>
  401a7c:	4b1a      	ldr	r3, [pc, #104]	@ (401ae8 <rt_thread_suspend+0x94>)
  401a7e:	429c      	cmp	r4, r3
  401a80:	d105      	bne.n	401a8e <rt_thread_suspend+0x3a>
  401a82:	f240 229d 	movw	r2, #669	@ 0x29d
  401a86:	4915      	ldr	r1, [pc, #84]	@ (401adc <rt_thread_suspend+0x88>)
  401a88:	4818      	ldr	r0, [pc, #96]	@ (401aec <rt_thread_suspend+0x98>)
  401a8a:	f7ff fa09 	bl	400ea0 <rt_assert_handler>
  401a8e:	f894 3034 	ldrb.w	r3, [r4, #52]	@ 0x34
  401a92:	f003 030f 	and.w	r3, r3, #15
  401a96:	2b01      	cmp	r3, #1
  401a98:	d11c      	bne.n	401ad4 <rt_thread_suspend+0x80>
  401a9a:	f000 fd39 	bl	402510 <rt_hw_interrupt_disable>
  401a9e:	4605      	mov	r5, r0
  401aa0:	f894 3034 	ldrb.w	r3, [r4, #52]	@ 0x34
  401aa4:	4620      	mov	r0, r4
  401aa6:	f023 030f 	bic.w	r3, r3, #15
  401aaa:	f043 0302 	orr.w	r3, r3, #2
  401aae:	f884 3034 	strb.w	r3, [r4, #52]	@ 0x34
  401ab2:	f7ff fe83 	bl	4017bc <rt_schedule_remove_thread>
  401ab6:	f104 004c 	add.w	r0, r4, #76	@ 0x4c
  401aba:	f000 faff 	bl	4020bc <rt_timer_stop>
  401abe:	4628      	mov	r0, r5
  401ac0:	f000 fd2a 	bl	402518 <rt_hw_interrupt_enable>
  401ac4:	4b0a      	ldr	r3, [pc, #40]	@ (401af0 <rt_thread_suspend+0x9c>)
  401ac6:	681b      	ldr	r3, [r3, #0]
  401ac8:	b90b      	cbnz	r3, 401ace <rt_thread_suspend+0x7a>
  401aca:	2000      	movs	r0, #0
  401acc:	bd38      	pop	{r3, r4, r5, pc}
  401ace:	4620      	mov	r0, r4
  401ad0:	4798      	blx	r3
  401ad2:	e7fa      	b.n	401aca <rt_thread_suspend+0x76>
  401ad4:	f04f 30ff 	mov.w	r0, #4294967295
  401ad8:	e7f8      	b.n	401acc <rt_thread_suspend+0x78>
  401ada:	bf00      	nop
  401adc:	00403021 	.word	0x00403021
  401ae0:	00402b4a 	.word	0x00402b4a
  401ae4:	00402b96 	.word	0x00402b96
  401ae8:	2040394c 	.word	0x2040394c
  401aec:	00402c13 	.word	0x00402c13
  401af0:	20403b68 	.word	0x20403b68

00401af4 <rt_thread_sleep>:
  401af4:	b5f7      	push	{r0, r1, r2, r4, r5, r6, r7, lr}
  401af6:	9001      	str	r0, [sp, #4]
  401af8:	f000 fd0a 	bl	402510 <rt_hw_interrupt_disable>
  401afc:	4f34      	ldr	r7, [pc, #208]	@ (401bd0 <rt_thread_sleep+0xdc>)
  401afe:	4604      	mov	r4, r0
  401b00:	683b      	ldr	r3, [r7, #0]
  401b02:	b92b      	cbnz	r3, 401b10 <rt_thread_sleep+0x1c>
  401b04:	f44f 72ff 	mov.w	r2, #510	@ 0x1fe
  401b08:	4932      	ldr	r1, [pc, #200]	@ (401bd4 <rt_thread_sleep+0xe0>)
  401b0a:	4833      	ldr	r0, [pc, #204]	@ (401bd8 <rt_thread_sleep+0xe4>)
  401b0c:	f7ff f9c8 	bl	400ea0 <rt_assert_handler>
  401b10:	f000 fcfe 	bl	402510 <rt_hw_interrupt_disable>
  401b14:	4605      	mov	r5, r0
  401b16:	f7ff fead 	bl	401874 <rt_critical_level>
  401b1a:	b128      	cbz	r0, 401b28 <rt_thread_sleep+0x34>
  401b1c:	f44f 72ff 	mov.w	r2, #510	@ 0x1fe
  401b20:	492c      	ldr	r1, [pc, #176]	@ (401bd4 <rt_thread_sleep+0xe0>)
  401b22:	482d      	ldr	r0, [pc, #180]	@ (401bd8 <rt_thread_sleep+0xe4>)
  401b24:	f7ff f9bc 	bl	400ea0 <rt_assert_handler>
  401b28:	4628      	mov	r0, r5
  401b2a:	f000 fcf5 	bl	402518 <rt_hw_interrupt_enable>
  401b2e:	f000 fcef 	bl	402510 <rt_hw_interrupt_disable>
  401b32:	4605      	mov	r5, r0
  401b34:	f7ff f93a 	bl	400dac <rt_interrupt_get_nest>
  401b38:	b128      	cbz	r0, 401b46 <rt_thread_sleep+0x52>
  401b3a:	f44f 72ff 	mov.w	r2, #510	@ 0x1fe
  401b3e:	4925      	ldr	r1, [pc, #148]	@ (401bd4 <rt_thread_sleep+0xe0>)
  401b40:	4825      	ldr	r0, [pc, #148]	@ (401bd8 <rt_thread_sleep+0xe4>)
  401b42:	f7ff f9ad 	bl	400ea0 <rt_assert_handler>
  401b46:	4628      	mov	r0, r5
  401b48:	f000 fce6 	bl	402518 <rt_hw_interrupt_enable>
  401b4c:	4620      	mov	r0, r4
  401b4e:	f000 fce3 	bl	402518 <rt_hw_interrupt_enable>
  401b52:	f000 fcdd 	bl	402510 <rt_hw_interrupt_disable>
  401b56:	683c      	ldr	r4, [r7, #0]
  401b58:	4606      	mov	r6, r0
  401b5a:	b92c      	cbnz	r4, 401b68 <rt_thread_sleep+0x74>
  401b5c:	f44f 7201 	mov.w	r2, #516	@ 0x204
  401b60:	491c      	ldr	r1, [pc, #112]	@ (401bd4 <rt_thread_sleep+0xe0>)
  401b62:	481e      	ldr	r0, [pc, #120]	@ (401bdc <rt_thread_sleep+0xe8>)
  401b64:	f7ff f99c 	bl	400ea0 <rt_assert_handler>
  401b68:	4620      	mov	r0, r4
  401b6a:	f7ff fd45 	bl	4015f8 <rt_object_get_type>
  401b6e:	2801      	cmp	r0, #1
  401b70:	d005      	beq.n	401b7e <rt_thread_sleep+0x8a>
  401b72:	f240 2205 	movw	r2, #517	@ 0x205
  401b76:	4917      	ldr	r1, [pc, #92]	@ (401bd4 <rt_thread_sleep+0xe0>)
  401b78:	4819      	ldr	r0, [pc, #100]	@ (401be0 <rt_thread_sleep+0xec>)
  401b7a:	f7ff f991 	bl	400ea0 <rt_assert_handler>
  401b7e:	f104 054c 	add.w	r5, r4, #76	@ 0x4c
  401b82:	4620      	mov	r0, r4
  401b84:	f7ff ff66 	bl	401a54 <rt_thread_suspend>
  401b88:	2100      	movs	r1, #0
  401b8a:	aa01      	add	r2, sp, #4
  401b8c:	4628      	mov	r0, r5
  401b8e:	f000 facb 	bl	402128 <rt_timer_control>
  401b92:	4628      	mov	r0, r5
  401b94:	f000 fa0e 	bl	401fb4 <rt_timer_start>
  401b98:	4630      	mov	r0, r6
  401b9a:	f000 fcbd 	bl	402518 <rt_hw_interrupt_enable>
  401b9e:	f000 fcb7 	bl	402510 <rt_hw_interrupt_disable>
  401ba2:	2801      	cmp	r0, #1
  401ba4:	4605      	mov	r5, r0
  401ba6:	d105      	bne.n	401bb4 <rt_thread_sleep+0xc0>
  401ba8:	f240 2211 	movw	r2, #529	@ 0x211
  401bac:	4909      	ldr	r1, [pc, #36]	@ (401bd4 <rt_thread_sleep+0xe0>)
  401bae:	480a      	ldr	r0, [pc, #40]	@ (401bd8 <rt_thread_sleep+0xe4>)
  401bb0:	f7ff f976 	bl	400ea0 <rt_assert_handler>
  401bb4:	4628      	mov	r0, r5
  401bb6:	f000 fcaf 	bl	402518 <rt_hw_interrupt_enable>
  401bba:	f7ff fd87 	bl	4016cc <rt_schedule>
  401bbe:	6b23      	ldr	r3, [r4, #48]	@ 0x30
  401bc0:	2000      	movs	r0, #0
  401bc2:	3302      	adds	r3, #2
  401bc4:	bf04      	itt	eq
  401bc6:	2300      	moveq	r3, #0
  401bc8:	6323      	streq	r3, [r4, #48]	@ 0x30
  401bca:	b003      	add	sp, #12
  401bcc:	bdf0      	pop	{r4, r5, r6, r7, pc}
  401bce:	bf00      	nop
  401bd0:	20403a58 	.word	0x20403a58
  401bd4:	00403045 	.word	0x00403045
  401bd8:	00402a35 	.word	0x00402a35
  401bdc:	00402b4a 	.word	0x00402b4a
  401be0:	00402b96 	.word	0x00402b96

00401be4 <rt_thread_delay>:
  401be4:	b508      	push	{r3, lr}
  401be6:	f7ff ff85 	bl	401af4 <rt_thread_sleep>
  401bea:	2000      	movs	r0, #0
  401bec:	bd08      	pop	{r3, pc}

00401bee <rt_thread_mdelay>:
  401bee:	b508      	push	{r3, lr}
  401bf0:	f7fe fe74 	bl	4008dc <rt_tick_from_millisecond>
  401bf4:	f7ff ff7e 	bl	401af4 <rt_thread_sleep>
  401bf8:	2000      	movs	r0, #0
  401bfa:	bd08      	pop	{r3, pc}

00401bfc <rt_thread_resume>:
  401bfc:	b538      	push	{r3, r4, r5, lr}
  401bfe:	4604      	mov	r4, r0
  401c00:	b928      	cbnz	r0, 401c0e <rt_thread_resume+0x12>
  401c02:	f240 22c7 	movw	r2, #711	@ 0x2c7
  401c06:	491b      	ldr	r1, [pc, #108]	@ (401c74 <rt_thread_resume+0x78>)
  401c08:	481b      	ldr	r0, [pc, #108]	@ (401c78 <rt_thread_resume+0x7c>)
  401c0a:	f7ff f949 	bl	400ea0 <rt_assert_handler>
  401c0e:	4620      	mov	r0, r4
  401c10:	f7ff fcf2 	bl	4015f8 <rt_object_get_type>
  401c14:	2801      	cmp	r0, #1
  401c16:	d005      	beq.n	401c24 <rt_thread_resume+0x28>
  401c18:	f44f 7232 	mov.w	r2, #712	@ 0x2c8
  401c1c:	4915      	ldr	r1, [pc, #84]	@ (401c74 <rt_thread_resume+0x78>)
  401c1e:	4817      	ldr	r0, [pc, #92]	@ (401c7c <rt_thread_resume+0x80>)
  401c20:	f7ff f93e 	bl	400ea0 <rt_assert_handler>
  401c24:	f894 3034 	ldrb.w	r3, [r4, #52]	@ 0x34
  401c28:	f003 030f 	and.w	r3, r3, #15
  401c2c:	2b02      	cmp	r3, #2
  401c2e:	d11d      	bne.n	401c6c <rt_thread_resume+0x70>
  401c30:	f000 fc6e 	bl	402510 <rt_hw_interrupt_disable>
  401c34:	e9d4 1205 	ldrd	r1, r2, [r4, #20]
  401c38:	4605      	mov	r5, r0
  401c3a:	604a      	str	r2, [r1, #4]
  401c3c:	6961      	ldr	r1, [r4, #20]
  401c3e:	f104 0314 	add.w	r3, r4, #20
  401c42:	6011      	str	r1, [r2, #0]
  401c44:	f104 004c 	add.w	r0, r4, #76	@ 0x4c
  401c48:	e9c4 3305 	strd	r3, r3, [r4, #20]
  401c4c:	f000 fa36 	bl	4020bc <rt_timer_stop>
  401c50:	4628      	mov	r0, r5
  401c52:	f000 fc61 	bl	402518 <rt_hw_interrupt_enable>
  401c56:	4620      	mov	r0, r4
  401c58:	f7ff fd7e 	bl	401758 <rt_schedule_insert_thread>
  401c5c:	4b08      	ldr	r3, [pc, #32]	@ (401c80 <rt_thread_resume+0x84>)
  401c5e:	681b      	ldr	r3, [r3, #0]
  401c60:	b90b      	cbnz	r3, 401c66 <rt_thread_resume+0x6a>
  401c62:	2000      	movs	r0, #0
  401c64:	bd38      	pop	{r3, r4, r5, pc}
  401c66:	4620      	mov	r0, r4
  401c68:	4798      	blx	r3
  401c6a:	e7fa      	b.n	401c62 <rt_thread_resume+0x66>
  401c6c:	f04f 30ff 	mov.w	r0, #4294967295
  401c70:	e7f8      	b.n	401c64 <rt_thread_resume+0x68>
  401c72:	bf00      	nop
  401c74:	00403010 	.word	0x00403010
  401c78:	00402b4a 	.word	0x00402b4a
  401c7c:	00402b96 	.word	0x00402b96
  401c80:	20403b64 	.word	0x20403b64

00401c84 <rt_thread_startup>:
  401c84:	b510      	push	{r4, lr}
  401c86:	4604      	mov	r4, r0
  401c88:	b928      	cbnz	r0, 401c96 <rt_thread_startup+0x12>
  401c8a:	f240 1217 	movw	r2, #279	@ 0x117
  401c8e:	4916      	ldr	r1, [pc, #88]	@ (401ce8 <rt_thread_startup+0x64>)
  401c90:	4816      	ldr	r0, [pc, #88]	@ (401cec <rt_thread_startup+0x68>)
  401c92:	f7ff f905 	bl	400ea0 <rt_assert_handler>
  401c96:	f894 3034 	ldrb.w	r3, [r4, #52]	@ 0x34
  401c9a:	071b      	lsls	r3, r3, #28
  401c9c:	d005      	beq.n	401caa <rt_thread_startup+0x26>
  401c9e:	f44f 728c 	mov.w	r2, #280	@ 0x118
  401ca2:	4911      	ldr	r1, [pc, #68]	@ (401ce8 <rt_thread_startup+0x64>)
  401ca4:	4812      	ldr	r0, [pc, #72]	@ (401cf0 <rt_thread_startup+0x6c>)
  401ca6:	f7ff f8fb 	bl	400ea0 <rt_assert_handler>
  401caa:	4620      	mov	r0, r4
  401cac:	f7ff fca4 	bl	4015f8 <rt_object_get_type>
  401cb0:	2801      	cmp	r0, #1
  401cb2:	d005      	beq.n	401cc0 <rt_thread_startup+0x3c>
  401cb4:	f240 1219 	movw	r2, #281	@ 0x119
  401cb8:	490b      	ldr	r1, [pc, #44]	@ (401ce8 <rt_thread_startup+0x64>)
  401cba:	480e      	ldr	r0, [pc, #56]	@ (401cf4 <rt_thread_startup+0x70>)
  401cbc:	f7ff f8f0 	bl	400ea0 <rt_assert_handler>
  401cc0:	2301      	movs	r3, #1
  401cc2:	f894 2036 	ldrb.w	r2, [r4, #54]	@ 0x36
  401cc6:	4620      	mov	r0, r4
  401cc8:	4093      	lsls	r3, r2
  401cca:	63a3      	str	r3, [r4, #56]	@ 0x38
  401ccc:	2302      	movs	r3, #2
  401cce:	f884 2035 	strb.w	r2, [r4, #53]	@ 0x35
  401cd2:	f884 3034 	strb.w	r3, [r4, #52]	@ 0x34
  401cd6:	f7ff ff91 	bl	401bfc <rt_thread_resume>
  401cda:	4b07      	ldr	r3, [pc, #28]	@ (401cf8 <rt_thread_startup+0x74>)
  401cdc:	681b      	ldr	r3, [r3, #0]
  401cde:	b10b      	cbz	r3, 401ce4 <rt_thread_startup+0x60>
  401ce0:	f7ff fcf4 	bl	4016cc <rt_schedule>
  401ce4:	2000      	movs	r0, #0
  401ce6:	bd10      	pop	{r4, pc}
  401ce8:	00403066 	.word	0x00403066
  401cec:	00402b4a 	.word	0x00402b4a
  401cf0:	00402c23 	.word	0x00402c23
  401cf4:	00402b96 	.word	0x00402b96
  401cf8:	20403a58 	.word	0x20403a58

00401cfc <rt_thread_control>:
  401cfc:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  401cfe:	460d      	mov	r5, r1
  401d00:	4616      	mov	r6, r2
  401d02:	4604      	mov	r4, r0
  401d04:	b928      	cbnz	r0, 401d12 <rt_thread_control+0x16>
  401d06:	f240 224a 	movw	r2, #586	@ 0x24a
  401d0a:	491e      	ldr	r1, [pc, #120]	@ (401d84 <rt_thread_control+0x88>)
  401d0c:	481e      	ldr	r0, [pc, #120]	@ (401d88 <rt_thread_control+0x8c>)
  401d0e:	f7ff f8c7 	bl	400ea0 <rt_assert_handler>
  401d12:	4620      	mov	r0, r4
  401d14:	f7ff fc70 	bl	4015f8 <rt_object_get_type>
  401d18:	2801      	cmp	r0, #1
  401d1a:	d005      	beq.n	401d28 <rt_thread_control+0x2c>
  401d1c:	f240 224b 	movw	r2, #587	@ 0x24b
  401d20:	4918      	ldr	r1, [pc, #96]	@ (401d84 <rt_thread_control+0x88>)
  401d22:	481a      	ldr	r0, [pc, #104]	@ (401d8c <rt_thread_control+0x90>)
  401d24:	f7ff f8bc 	bl	400ea0 <rt_assert_handler>
  401d28:	2d01      	cmp	r5, #1
  401d2a:	d027      	beq.n	401d7c <rt_thread_control+0x80>
  401d2c:	2d02      	cmp	r5, #2
  401d2e:	d002      	beq.n	401d36 <rt_thread_control+0x3a>
  401d30:	b305      	cbz	r5, 401d74 <rt_thread_control+0x78>
  401d32:	2000      	movs	r0, #0
  401d34:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
  401d36:	f000 fbeb 	bl	402510 <rt_hw_interrupt_disable>
  401d3a:	f894 5034 	ldrb.w	r5, [r4, #52]	@ 0x34
  401d3e:	4607      	mov	r7, r0
  401d40:	f005 050f 	and.w	r5, r5, #15
  401d44:	2d01      	cmp	r5, #1
  401d46:	d10e      	bne.n	401d66 <rt_thread_control+0x6a>
  401d48:	4620      	mov	r0, r4
  401d4a:	f7ff fd37 	bl	4017bc <rt_schedule_remove_thread>
  401d4e:	7833      	ldrb	r3, [r6, #0]
  401d50:	4620      	mov	r0, r4
  401d52:	409d      	lsls	r5, r3
  401d54:	f884 3035 	strb.w	r3, [r4, #53]	@ 0x35
  401d58:	63a5      	str	r5, [r4, #56]	@ 0x38
  401d5a:	f7ff fcfd 	bl	401758 <rt_schedule_insert_thread>
  401d5e:	4638      	mov	r0, r7
  401d60:	f000 fbda 	bl	402518 <rt_hw_interrupt_enable>
  401d64:	e7e5      	b.n	401d32 <rt_thread_control+0x36>
  401d66:	2301      	movs	r3, #1
  401d68:	7832      	ldrb	r2, [r6, #0]
  401d6a:	4093      	lsls	r3, r2
  401d6c:	f884 2035 	strb.w	r2, [r4, #53]	@ 0x35
  401d70:	63a3      	str	r3, [r4, #56]	@ 0x38
  401d72:	e7f4      	b.n	401d5e <rt_thread_control+0x62>
  401d74:	4620      	mov	r0, r4
  401d76:	f7ff ff85 	bl	401c84 <rt_thread_startup>
  401d7a:	e7da      	b.n	401d32 <rt_thread_control+0x36>
  401d7c:	4620      	mov	r0, r4
  401d7e:	f7ff fdf5 	bl	40196c <rt_thread_delete>
  401d82:	e7d6      	b.n	401d32 <rt_thread_control+0x36>
  401d84:	00403033 	.word	0x00403033
  401d88:	00402b4a 	.word	0x00402b4a
  401d8c:	00402b96 	.word	0x00402b96

00401d90 <_rt_thread_init.isra.0>:
  401d90:	b5f7      	push	{r0, r1, r2, r4, r5, r6, r7, lr}
  401d92:	4604      	mov	r4, r0
  401d94:	4618      	mov	r0, r3
  401d96:	9b08      	ldr	r3, [sp, #32]
  401d98:	f104 0714 	add.w	r7, r4, #20
  401d9c:	e9c4 1208 	strd	r1, r2, [r4, #32]
  401da0:	e9c4 030a 	strd	r0, r3, [r4, #40]	@ 0x28
  401da4:	461a      	mov	r2, r3
  401da6:	2123      	movs	r1, #35	@ 0x23
  401da8:	e9c4 7705 	strd	r7, r7, [r4, #20]
  401dac:	f89d 5024 	ldrb.w	r5, [sp, #36]	@ 0x24
  401db0:	9e0a      	ldr	r6, [sp, #40]	@ 0x28
  401db2:	f7ff f815 	bl	400de0 <rt_memset>
  401db6:	6ae2      	ldr	r2, [r4, #44]	@ 0x2c
  401db8:	6aa1      	ldr	r1, [r4, #40]	@ 0x28
  401dba:	3a04      	subs	r2, #4
  401dbc:	440a      	add	r2, r1
  401dbe:	4b18      	ldr	r3, [pc, #96]	@ (401e20 <_rt_thread_init.isra.0+0x90>)
  401dc0:	e9d4 0108 	ldrd	r0, r1, [r4, #32]
  401dc4:	f000 fb54 	bl	402470 <rt_hw_stack_init>
  401dc8:	6aa1      	ldr	r1, [r4, #40]	@ 0x28
  401dca:	61e0      	str	r0, [r4, #28]
  401dcc:	f000 fb70 	bl	4024b0 <rt_hw_set_stack_limit>
  401dd0:	2d1f      	cmp	r5, #31
  401dd2:	d904      	bls.n	401dde <_rt_thread_init.isra.0+0x4e>
  401dd4:	229c      	movs	r2, #156	@ 0x9c
  401dd6:	4913      	ldr	r1, [pc, #76]	@ (401e24 <_rt_thread_init.isra.0+0x94>)
  401dd8:	4813      	ldr	r0, [pc, #76]	@ (401e28 <_rt_thread_init.isra.0+0x98>)
  401dda:	f7ff f861 	bl	400ea0 <rt_assert_handler>
  401dde:	2300      	movs	r3, #0
  401de0:	e9c4 6611 	strd	r6, r6, [r4, #68]	@ 0x44
  401de4:	e9c4 331f 	strd	r3, r3, [r4, #124]	@ 0x7c
  401de8:	63a3      	str	r3, [r4, #56]	@ 0x38
  401dea:	6323      	str	r3, [r4, #48]	@ 0x30
  401dec:	f884 3034 	strb.w	r3, [r4, #52]	@ 0x34
  401df0:	f884 5036 	strb.w	r5, [r4, #54]	@ 0x36
  401df4:	f884 5035 	strb.w	r5, [r4, #53]	@ 0x35
  401df8:	4621      	mov	r1, r4
  401dfa:	e9cd 3300 	strd	r3, r3, [sp]
  401dfe:	4a0b      	ldr	r2, [pc, #44]	@ (401e2c <_rt_thread_init.isra.0+0x9c>)
  401e00:	4623      	mov	r3, r4
  401e02:	f104 004c 	add.w	r0, r4, #76	@ 0x4c
  401e06:	f000 f87b 	bl	401f00 <rt_timer_init>
  401e0a:	4b09      	ldr	r3, [pc, #36]	@ (401e30 <_rt_thread_init.isra.0+0xa0>)
  401e0c:	681b      	ldr	r3, [r3, #0]
  401e0e:	b123      	cbz	r3, 401e1a <_rt_thread_init.isra.0+0x8a>
  401e10:	4620      	mov	r0, r4
  401e12:	b003      	add	sp, #12
  401e14:	e8bd 40f0 	ldmia.w	sp!, {r4, r5, r6, r7, lr}
  401e18:	4718      	bx	r3
  401e1a:	b003      	add	sp, #12
  401e1c:	bdf0      	pop	{r4, r5, r6, r7, pc}
  401e1e:	bf00      	nop
  401e20:	004018f9 	.word	0x004018f9
  401e24:	00403078 	.word	0x00403078
  401e28:	00402c5a 	.word	0x00402c5a
  401e2c:	00401881 	.word	0x00401881
  401e30:	20403b60 	.word	0x20403b60

00401e34 <rt_thread_create>:
  401e34:	b5f0      	push	{r4, r5, r6, r7, lr}
  401e36:	460e      	mov	r6, r1
  401e38:	b085      	sub	sp, #20
  401e3a:	4601      	mov	r1, r0
  401e3c:	2001      	movs	r0, #1
  401e3e:	4617      	mov	r7, r2
  401e40:	461d      	mov	r5, r3
  401e42:	f7ff fb49 	bl	4014d8 <rt_object_allocate>
  401e46:	4604      	mov	r4, r0
  401e48:	b138      	cbz	r0, 401e5a <rt_thread_create+0x26>
  401e4a:	4628      	mov	r0, r5
  401e4c:	f7ff f906 	bl	40105c <rt_malloc>
  401e50:	4603      	mov	r3, r0
  401e52:	b930      	cbnz	r0, 401e62 <rt_thread_create+0x2e>
  401e54:	4620      	mov	r0, r4
  401e56:	f7ff fb89 	bl	40156c <rt_object_delete>
  401e5a:	2400      	movs	r4, #0
  401e5c:	4620      	mov	r0, r4
  401e5e:	b005      	add	sp, #20
  401e60:	bdf0      	pop	{r4, r5, r6, r7, pc}
  401e62:	9a0b      	ldr	r2, [sp, #44]	@ 0x2c
  401e64:	4631      	mov	r1, r6
  401e66:	9202      	str	r2, [sp, #8]
  401e68:	f89d 2028 	ldrb.w	r2, [sp, #40]	@ 0x28
  401e6c:	4620      	mov	r0, r4
  401e6e:	e9cd 5200 	strd	r5, r2, [sp]
  401e72:	463a      	mov	r2, r7
  401e74:	f7ff ff8c 	bl	401d90 <_rt_thread_init.isra.0>
  401e78:	e7f0      	b.n	401e5c <rt_thread_create+0x28>
	...

00401e7c <rt_thread_init>:
  401e7c:	e92d 41ff 	stmdb	sp!, {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
  401e80:	f8dd 8028 	ldr.w	r8, [sp, #40]	@ 0x28
  401e84:	460f      	mov	r7, r1
  401e86:	4615      	mov	r5, r2
  401e88:	461e      	mov	r6, r3
  401e8a:	4604      	mov	r4, r0
  401e8c:	b920      	cbnz	r0, 401e98 <rt_thread_init+0x1c>
  401e8e:	22ec      	movs	r2, #236	@ 0xec
  401e90:	4913      	ldr	r1, [pc, #76]	@ (401ee0 <rt_thread_init+0x64>)
  401e92:	4814      	ldr	r0, [pc, #80]	@ (401ee4 <rt_thread_init+0x68>)
  401e94:	f7ff f804 	bl	400ea0 <rt_assert_handler>
  401e98:	f1b8 0f00 	cmp.w	r8, #0
  401e9c:	d104      	bne.n	401ea8 <rt_thread_init+0x2c>
  401e9e:	22ed      	movs	r2, #237	@ 0xed
  401ea0:	490f      	ldr	r1, [pc, #60]	@ (401ee0 <rt_thread_init+0x64>)
  401ea2:	4811      	ldr	r0, [pc, #68]	@ (401ee8 <rt_thread_init+0x6c>)
  401ea4:	f7fe fffc 	bl	400ea0 <rt_assert_handler>
  401ea8:	2284      	movs	r2, #132	@ 0x84
  401eaa:	2100      	movs	r1, #0
  401eac:	4620      	mov	r0, r4
  401eae:	f7fe ff97 	bl	400de0 <rt_memset>
  401eb2:	463a      	mov	r2, r7
  401eb4:	4620      	mov	r0, r4
  401eb6:	2101      	movs	r1, #1
  401eb8:	f7ff fa9e 	bl	4013f8 <rt_object_init>
  401ebc:	9b0d      	ldr	r3, [sp, #52]	@ 0x34
  401ebe:	4620      	mov	r0, r4
  401ec0:	9302      	str	r3, [sp, #8]
  401ec2:	f89d 3030 	ldrb.w	r3, [sp, #48]	@ 0x30
  401ec6:	4632      	mov	r2, r6
  401ec8:	9301      	str	r3, [sp, #4]
  401eca:	9b0b      	ldr	r3, [sp, #44]	@ 0x2c
  401ecc:	4629      	mov	r1, r5
  401ece:	9300      	str	r3, [sp, #0]
  401ed0:	4643      	mov	r3, r8
  401ed2:	f7ff ff5d 	bl	401d90 <_rt_thread_init.isra.0>
  401ed6:	2000      	movs	r0, #0
  401ed8:	b004      	add	sp, #16
  401eda:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
  401ede:	bf00      	nop
  401ee0:	00403088 	.word	0x00403088
  401ee4:	00402b4a 	.word	0x00402b4a
  401ee8:	00402c7c 	.word	0x00402c7c

00401eec <_rt_timer_remove>:
  401eec:	e9d0 1205 	ldrd	r1, r2, [r0, #20]
  401ef0:	604a      	str	r2, [r1, #4]
  401ef2:	6941      	ldr	r1, [r0, #20]
  401ef4:	f100 0314 	add.w	r3, r0, #20
  401ef8:	6011      	str	r1, [r2, #0]
  401efa:	e9c0 3305 	strd	r3, r3, [r0, #20]
  401efe:	4770      	bx	lr

00401f00 <rt_timer_init>:
  401f00:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  401f02:	460f      	mov	r7, r1
  401f04:	4616      	mov	r6, r2
  401f06:	461d      	mov	r5, r3
  401f08:	4604      	mov	r4, r0
  401f0a:	b920      	cbnz	r0, 401f16 <rt_timer_init+0x16>
  401f0c:	22e4      	movs	r2, #228	@ 0xe4
  401f0e:	490c      	ldr	r1, [pc, #48]	@ (401f40 <rt_timer_init+0x40>)
  401f10:	480c      	ldr	r0, [pc, #48]	@ (401f44 <rt_timer_init+0x44>)
  401f12:	f7fe ffc5 	bl	400ea0 <rt_assert_handler>
  401f16:	463a      	mov	r2, r7
  401f18:	210a      	movs	r1, #10
  401f1a:	4620      	mov	r0, r4
  401f1c:	f7ff fa6c 	bl	4013f8 <rt_object_init>
  401f20:	f89d 301c 	ldrb.w	r3, [sp, #28]
  401f24:	e9c4 6507 	strd	r6, r5, [r4, #28]
  401f28:	f023 0301 	bic.w	r3, r3, #1
  401f2c:	7263      	strb	r3, [r4, #9]
  401f2e:	2300      	movs	r3, #0
  401f30:	62e3      	str	r3, [r4, #44]	@ 0x2c
  401f32:	9b06      	ldr	r3, [sp, #24]
  401f34:	62a3      	str	r3, [r4, #40]	@ 0x28
  401f36:	f104 0314 	add.w	r3, r4, #20
  401f3a:	e9c4 3305 	strd	r3, r3, [r4, #20]
  401f3e:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
  401f40:	004030d5 	.word	0x004030d5
  401f44:	00402c93 	.word	0x00402c93

00401f48 <rt_timer_detach>:
  401f48:	b538      	push	{r3, r4, r5, lr}
  401f4a:	4604      	mov	r4, r0
  401f4c:	b920      	cbnz	r0, 401f58 <rt_timer_detach+0x10>
  401f4e:	22f9      	movs	r2, #249	@ 0xf9
  401f50:	4914      	ldr	r1, [pc, #80]	@ (401fa4 <rt_timer_detach+0x5c>)
  401f52:	4815      	ldr	r0, [pc, #84]	@ (401fa8 <rt_timer_detach+0x60>)
  401f54:	f7fe ffa4 	bl	400ea0 <rt_assert_handler>
  401f58:	4620      	mov	r0, r4
  401f5a:	f7ff fb4d 	bl	4015f8 <rt_object_get_type>
  401f5e:	280a      	cmp	r0, #10
  401f60:	d004      	beq.n	401f6c <rt_timer_detach+0x24>
  401f62:	22fa      	movs	r2, #250	@ 0xfa
  401f64:	490f      	ldr	r1, [pc, #60]	@ (401fa4 <rt_timer_detach+0x5c>)
  401f66:	4811      	ldr	r0, [pc, #68]	@ (401fac <rt_timer_detach+0x64>)
  401f68:	f7fe ff9a 	bl	400ea0 <rt_assert_handler>
  401f6c:	4620      	mov	r0, r4
  401f6e:	f7ff fb31 	bl	4015d4 <rt_object_is_systemobject>
  401f72:	b920      	cbnz	r0, 401f7e <rt_timer_detach+0x36>
  401f74:	22fb      	movs	r2, #251	@ 0xfb
  401f76:	490b      	ldr	r1, [pc, #44]	@ (401fa4 <rt_timer_detach+0x5c>)
  401f78:	480d      	ldr	r0, [pc, #52]	@ (401fb0 <rt_timer_detach+0x68>)
  401f7a:	f7fe ff91 	bl	400ea0 <rt_assert_handler>
  401f7e:	f000 fac7 	bl	402510 <rt_hw_interrupt_disable>
  401f82:	4605      	mov	r5, r0
  401f84:	4620      	mov	r0, r4
  401f86:	f7ff ffb1 	bl	401eec <_rt_timer_remove>
  401f8a:	7a63      	ldrb	r3, [r4, #9]
  401f8c:	4628      	mov	r0, r5
  401f8e:	f023 0301 	bic.w	r3, r3, #1
  401f92:	7263      	strb	r3, [r4, #9]
  401f94:	f000 fac0 	bl	402518 <rt_hw_interrupt_enable>
  401f98:	4620      	mov	r0, r4
  401f9a:	f7ff fa77 	bl	40148c <rt_object_detach>
  401f9e:	2000      	movs	r0, #0
  401fa0:	bd38      	pop	{r3, r4, r5, pc}
  401fa2:	bf00      	nop
  401fa4:	004030c5 	.word	0x004030c5
  401fa8:	00402c93 	.word	0x00402c93
  401fac:	00402ca4 	.word	0x00402ca4
  401fb0:	00402ce0 	.word	0x00402ce0

00401fb4 <rt_timer_start>:
  401fb4:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  401fb6:	4604      	mov	r4, r0
  401fb8:	b928      	cbnz	r0, 401fc6 <rt_timer_start+0x12>
  401fba:	f44f 72b8 	mov.w	r2, #368	@ 0x170
  401fbe:	4935      	ldr	r1, [pc, #212]	@ (402094 <rt_timer_start+0xe0>)
  401fc0:	4835      	ldr	r0, [pc, #212]	@ (402098 <rt_timer_start+0xe4>)
  401fc2:	f7fe ff6d 	bl	400ea0 <rt_assert_handler>
  401fc6:	4620      	mov	r0, r4
  401fc8:	f7ff fb16 	bl	4015f8 <rt_object_get_type>
  401fcc:	280a      	cmp	r0, #10
  401fce:	d005      	beq.n	401fdc <rt_timer_start+0x28>
  401fd0:	f240 1271 	movw	r2, #369	@ 0x171
  401fd4:	492f      	ldr	r1, [pc, #188]	@ (402094 <rt_timer_start+0xe0>)
  401fd6:	4831      	ldr	r0, [pc, #196]	@ (40209c <rt_timer_start+0xe8>)
  401fd8:	f7fe ff62 	bl	400ea0 <rt_assert_handler>
  401fdc:	f000 fa98 	bl	402510 <rt_hw_interrupt_disable>
  401fe0:	4605      	mov	r5, r0
  401fe2:	4620      	mov	r0, r4
  401fe4:	f7ff ff82 	bl	401eec <_rt_timer_remove>
  401fe8:	7a63      	ldrb	r3, [r4, #9]
  401fea:	f023 0301 	bic.w	r3, r3, #1
  401fee:	7263      	strb	r3, [r4, #9]
  401ff0:	4b2b      	ldr	r3, [pc, #172]	@ (4020a0 <rt_timer_start+0xec>)
  401ff2:	681b      	ldr	r3, [r3, #0]
  401ff4:	b103      	cbz	r3, 401ff8 <rt_timer_start+0x44>
  401ff6:	4798      	blx	r3
  401ff8:	f06f 4300 	mvn.w	r3, #2147483648	@ 0x80000000
  401ffc:	6aa2      	ldr	r2, [r4, #40]	@ 0x28
  401ffe:	429a      	cmp	r2, r3
  402000:	d305      	bcc.n	40200e <rt_timer_start+0x5a>
  402002:	f44f 72c1 	mov.w	r2, #386	@ 0x182
  402006:	4923      	ldr	r1, [pc, #140]	@ (402094 <rt_timer_start+0xe0>)
  402008:	4826      	ldr	r0, [pc, #152]	@ (4020a4 <rt_timer_start+0xf0>)
  40200a:	f7fe ff49 	bl	400ea0 <rt_assert_handler>
  40200e:	f7fe fc49 	bl	4008a4 <rt_tick_get>
  402012:	6aa3      	ldr	r3, [r4, #40]	@ 0x28
  402014:	4a24      	ldr	r2, [pc, #144]	@ (4020a8 <rt_timer_start+0xf4>)
  402016:	4418      	add	r0, r3
  402018:	7a63      	ldrb	r3, [r4, #9]
  40201a:	f06f 4700 	mvn.w	r7, #2147483648	@ 0x80000000
  40201e:	f013 0f04 	tst.w	r3, #4
  402022:	4b22      	ldr	r3, [pc, #136]	@ (4020ac <rt_timer_start+0xf8>)
  402024:	bf18      	it	ne
  402026:	4613      	movne	r3, r2
  402028:	62e0      	str	r0, [r4, #44]	@ 0x2c
  40202a:	685e      	ldr	r6, [r3, #4]
  40202c:	461a      	mov	r2, r3
  40202e:	4296      	cmp	r6, r2
  402030:	681b      	ldr	r3, [r3, #0]
  402032:	d005      	beq.n	402040 <rt_timer_start+0x8c>
  402034:	6999      	ldr	r1, [r3, #24]
  402036:	4288      	cmp	r0, r1
  402038:	d0f8      	beq.n	40202c <rt_timer_start+0x78>
  40203a:	1a09      	subs	r1, r1, r0
  40203c:	42b9      	cmp	r1, r7
  40203e:	d2f5      	bcs.n	40202c <rt_timer_start+0x78>
  402040:	481b      	ldr	r0, [pc, #108]	@ (4020b0 <rt_timer_start+0xfc>)
  402042:	6801      	ldr	r1, [r0, #0]
  402044:	3101      	adds	r1, #1
  402046:	6001      	str	r1, [r0, #0]
  402048:	f104 0114 	add.w	r1, r4, #20
  40204c:	6059      	str	r1, [r3, #4]
  40204e:	6813      	ldr	r3, [r2, #0]
  402050:	6163      	str	r3, [r4, #20]
  402052:	6011      	str	r1, [r2, #0]
  402054:	7a63      	ldrb	r3, [r4, #9]
  402056:	61a2      	str	r2, [r4, #24]
  402058:	f043 0201 	orr.w	r2, r3, #1
  40205c:	7262      	strb	r2, [r4, #9]
  40205e:	f013 0404 	ands.w	r4, r3, #4
  402062:	d00d      	beq.n	402080 <rt_timer_start+0xcc>
  402064:	4b13      	ldr	r3, [pc, #76]	@ (4020b4 <rt_timer_start+0x100>)
  402066:	781b      	ldrb	r3, [r3, #0]
  402068:	2b01      	cmp	r3, #1
  40206a:	b2dc      	uxtb	r4, r3
  40206c:	d110      	bne.n	402090 <rt_timer_start+0xdc>
  40206e:	4812      	ldr	r0, [pc, #72]	@ (4020b8 <rt_timer_start+0x104>)
  402070:	f890 3034 	ldrb.w	r3, [r0, #52]	@ 0x34
  402074:	f003 030f 	and.w	r3, r3, #15
  402078:	2b02      	cmp	r3, #2
  40207a:	d109      	bne.n	402090 <rt_timer_start+0xdc>
  40207c:	f7ff fdbe 	bl	401bfc <rt_thread_resume>
  402080:	4628      	mov	r0, r5
  402082:	f000 fa49 	bl	402518 <rt_hw_interrupt_enable>
  402086:	b10c      	cbz	r4, 40208c <rt_timer_start+0xd8>
  402088:	f7ff fb20 	bl	4016cc <rt_schedule>
  40208c:	2000      	movs	r0, #0
  40208e:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
  402090:	2400      	movs	r4, #0
  402092:	e7f5      	b.n	402080 <rt_timer_start+0xcc>
  402094:	004030b6 	.word	0x004030b6
  402098:	00402c93 	.word	0x00402c93
  40209c:	00402ca4 	.word	0x00402ca4
  4020a0:	20403a34 	.word	0x20403a34
  4020a4:	00402d0a 	.word	0x00402d0a
  4020a8:	20403dfc 	.word	0x20403dfc
  4020ac:	20403e04 	.word	0x20403e04
  4020b0:	20403b6c 	.word	0x20403b6c
  4020b4:	20403244 	.word	0x20403244
  4020b8:	20403d78 	.word	0x20403d78

004020bc <rt_timer_stop>:
  4020bc:	b538      	push	{r3, r4, r5, lr}
  4020be:	4604      	mov	r4, r0
  4020c0:	b928      	cbnz	r0, 4020ce <rt_timer_stop+0x12>
  4020c2:	f240 12ed 	movw	r2, #493	@ 0x1ed
  4020c6:	4914      	ldr	r1, [pc, #80]	@ (402118 <rt_timer_stop+0x5c>)
  4020c8:	4814      	ldr	r0, [pc, #80]	@ (40211c <rt_timer_stop+0x60>)
  4020ca:	f7fe fee9 	bl	400ea0 <rt_assert_handler>
  4020ce:	4620      	mov	r0, r4
  4020d0:	f7ff fa92 	bl	4015f8 <rt_object_get_type>
  4020d4:	280a      	cmp	r0, #10
  4020d6:	d005      	beq.n	4020e4 <rt_timer_stop+0x28>
  4020d8:	f44f 72f7 	mov.w	r2, #494	@ 0x1ee
  4020dc:	490e      	ldr	r1, [pc, #56]	@ (402118 <rt_timer_stop+0x5c>)
  4020de:	4810      	ldr	r0, [pc, #64]	@ (402120 <rt_timer_stop+0x64>)
  4020e0:	f7fe fede 	bl	400ea0 <rt_assert_handler>
  4020e4:	7a63      	ldrb	r3, [r4, #9]
  4020e6:	07db      	lsls	r3, r3, #31
  4020e8:	d513      	bpl.n	402112 <rt_timer_stop+0x56>
  4020ea:	4b0e      	ldr	r3, [pc, #56]	@ (402124 <rt_timer_stop+0x68>)
  4020ec:	681b      	ldr	r3, [r3, #0]
  4020ee:	b10b      	cbz	r3, 4020f4 <rt_timer_stop+0x38>
  4020f0:	4620      	mov	r0, r4
  4020f2:	4798      	blx	r3
  4020f4:	f000 fa0c 	bl	402510 <rt_hw_interrupt_disable>
  4020f8:	4605      	mov	r5, r0
  4020fa:	4620      	mov	r0, r4
  4020fc:	f7ff fef6 	bl	401eec <_rt_timer_remove>
  402100:	7a63      	ldrb	r3, [r4, #9]
  402102:	4628      	mov	r0, r5
  402104:	f023 0301 	bic.w	r3, r3, #1
  402108:	7263      	strb	r3, [r4, #9]
  40210a:	f000 fa05 	bl	402518 <rt_hw_interrupt_enable>
  40210e:	2000      	movs	r0, #0
  402110:	bd38      	pop	{r3, r4, r5, pc}
  402112:	f04f 30ff 	mov.w	r0, #4294967295
  402116:	e7fb      	b.n	402110 <rt_timer_stop+0x54>
  402118:	004030a8 	.word	0x004030a8
  40211c:	00402c93 	.word	0x00402c93
  402120:	00402ca4 	.word	0x00402ca4
  402124:	20403a30 	.word	0x20403a30

00402128 <rt_timer_control>:
  402128:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  40212a:	460e      	mov	r6, r1
  40212c:	4615      	mov	r5, r2
  40212e:	4604      	mov	r4, r0
  402130:	b928      	cbnz	r0, 40213e <rt_timer_control+0x16>
  402132:	f240 2211 	movw	r2, #529	@ 0x211
  402136:	491e      	ldr	r1, [pc, #120]	@ (4021b0 <rt_timer_control+0x88>)
  402138:	481e      	ldr	r0, [pc, #120]	@ (4021b4 <rt_timer_control+0x8c>)
  40213a:	f7fe feb1 	bl	400ea0 <rt_assert_handler>
  40213e:	4620      	mov	r0, r4
  402140:	f7ff fa5a 	bl	4015f8 <rt_object_get_type>
  402144:	280a      	cmp	r0, #10
  402146:	d005      	beq.n	402154 <rt_timer_control+0x2c>
  402148:	f240 2212 	movw	r2, #530	@ 0x212
  40214c:	4918      	ldr	r1, [pc, #96]	@ (4021b0 <rt_timer_control+0x88>)
  40214e:	481a      	ldr	r0, [pc, #104]	@ (4021b8 <rt_timer_control+0x90>)
  402150:	f7fe fea6 	bl	400ea0 <rt_assert_handler>
  402154:	f000 f9dc 	bl	402510 <rt_hw_interrupt_disable>
  402158:	4607      	mov	r7, r0
  40215a:	2e04      	cmp	r6, #4
  40215c:	d814      	bhi.n	402188 <rt_timer_control+0x60>
  40215e:	e8df f006 	tbb	[pc, r6]
  402162:	0306      	.short	0x0306
  402164:	1d18      	.short	0x1d18
  402166:	21          	.byte	0x21
  402167:	00          	.byte	0x00
  402168:	6aa3      	ldr	r3, [r4, #40]	@ 0x28
  40216a:	602b      	str	r3, [r5, #0]
  40216c:	e00c      	b.n	402188 <rt_timer_control+0x60>
  40216e:	f06f 4300 	mvn.w	r3, #2147483648	@ 0x80000000
  402172:	682a      	ldr	r2, [r5, #0]
  402174:	429a      	cmp	r2, r3
  402176:	d305      	bcc.n	402184 <rt_timer_control+0x5c>
  402178:	f44f 7207 	mov.w	r2, #540	@ 0x21c
  40217c:	490c      	ldr	r1, [pc, #48]	@ (4021b0 <rt_timer_control+0x88>)
  40217e:	480f      	ldr	r0, [pc, #60]	@ (4021bc <rt_timer_control+0x94>)
  402180:	f7fe fe8e 	bl	400ea0 <rt_assert_handler>
  402184:	682b      	ldr	r3, [r5, #0]
  402186:	62a3      	str	r3, [r4, #40]	@ 0x28
  402188:	4638      	mov	r0, r7
  40218a:	f000 f9c5 	bl	402518 <rt_hw_interrupt_enable>
  40218e:	2000      	movs	r0, #0
  402190:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
  402192:	7a63      	ldrb	r3, [r4, #9]
  402194:	f023 0302 	bic.w	r3, r3, #2
  402198:	7263      	strb	r3, [r4, #9]
  40219a:	e7f5      	b.n	402188 <rt_timer_control+0x60>
  40219c:	7a63      	ldrb	r3, [r4, #9]
  40219e:	f043 0302 	orr.w	r3, r3, #2
  4021a2:	e7f9      	b.n	402198 <rt_timer_control+0x70>
  4021a4:	7a63      	ldrb	r3, [r4, #9]
  4021a6:	f013 0301 	ands.w	r3, r3, #1
  4021aa:	bf18      	it	ne
  4021ac:	2301      	movne	r3, #1
  4021ae:	e7dc      	b.n	40216a <rt_timer_control+0x42>
  4021b0:	00403097 	.word	0x00403097
  4021b4:	00402c93 	.word	0x00402c93
  4021b8:	00402ca4 	.word	0x00402ca4
  4021bc:	00402d2d 	.word	0x00402d2d

004021c0 <rt_timer_check>:
  4021c0:	e92d 4ff7 	stmdb	sp!, {r0, r1, r2, r4, r5, r6, r7, r8, r9, sl, fp, lr}
  4021c4:	466e      	mov	r6, sp
  4021c6:	e9cd 6600 	strd	r6, r6, [sp]
  4021ca:	f7fe fb6b 	bl	4008a4 <rt_tick_get>
  4021ce:	4605      	mov	r5, r0
  4021d0:	f000 f99e 	bl	402510 <rt_hw_interrupt_disable>
  4021d4:	4680      	mov	r8, r0
  4021d6:	f8df 90a0 	ldr.w	r9, [pc, #160]	@ 402278 <rt_timer_check+0xb8>
  4021da:	f8df a0a0 	ldr.w	sl, [pc, #160]	@ 40227c <rt_timer_check+0xbc>
  4021de:	f8df b0a0 	ldr.w	fp, [pc, #160]	@ 402280 <rt_timer_check+0xc0>
  4021e2:	f8d9 4000 	ldr.w	r4, [r9]
  4021e6:	454c      	cmp	r4, r9
  4021e8:	d007      	beq.n	4021fa <rt_timer_check+0x3a>
  4021ea:	f06f 4200 	mvn.w	r2, #2147483648	@ 0x80000000
  4021ee:	69a3      	ldr	r3, [r4, #24]
  4021f0:	f1a4 0714 	sub.w	r7, r4, #20
  4021f4:	1aeb      	subs	r3, r5, r3
  4021f6:	4293      	cmp	r3, r2
  4021f8:	d305      	bcc.n	402206 <rt_timer_check+0x46>
  4021fa:	4640      	mov	r0, r8
  4021fc:	f000 f98c 	bl	402518 <rt_hw_interrupt_enable>
  402200:	b003      	add	sp, #12
  402202:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
  402206:	f8da 3000 	ldr.w	r3, [sl]
  40220a:	b10b      	cbz	r3, 402210 <rt_timer_check+0x50>
  40220c:	4638      	mov	r0, r7
  40220e:	4798      	blx	r3
  402210:	4638      	mov	r0, r7
  402212:	f7ff fe6b 	bl	401eec <_rt_timer_remove>
  402216:	f814 3c0b 	ldrb.w	r3, [r4, #-11]
  40221a:	079a      	lsls	r2, r3, #30
  40221c:	bf5c      	itt	pl
  40221e:	f023 0301 	bicpl.w	r3, r3, #1
  402222:	f804 3c0b 	strbpl.w	r3, [r4, #-11]
  402226:	9b00      	ldr	r3, [sp, #0]
  402228:	605c      	str	r4, [r3, #4]
  40222a:	6023      	str	r3, [r4, #0]
  40222c:	6066      	str	r6, [r4, #4]
  40222e:	e9d4 3002 	ldrd	r3, r0, [r4, #8]
  402232:	9400      	str	r4, [sp, #0]
  402234:	4798      	blx	r3
  402236:	f7fe fb35 	bl	4008a4 <rt_tick_get>
  40223a:	f8db 3000 	ldr.w	r3, [fp]
  40223e:	4605      	mov	r5, r0
  402240:	b10b      	cbz	r3, 402246 <rt_timer_check+0x86>
  402242:	4638      	mov	r0, r7
  402244:	4798      	blx	r3
  402246:	9b00      	ldr	r3, [sp, #0]
  402248:	42b3      	cmp	r3, r6
  40224a:	d0ca      	beq.n	4021e2 <rt_timer_check+0x22>
  40224c:	e9d4 2300 	ldrd	r2, r3, [r4]
  402250:	6053      	str	r3, [r2, #4]
  402252:	6822      	ldr	r2, [r4, #0]
  402254:	601a      	str	r2, [r3, #0]
  402256:	f814 3c0b 	ldrb.w	r3, [r4, #-11]
  40225a:	e9c4 4400 	strd	r4, r4, [r4]
  40225e:	f003 0203 	and.w	r2, r3, #3
  402262:	2a03      	cmp	r2, #3
  402264:	d1bd      	bne.n	4021e2 <rt_timer_check+0x22>
  402266:	f023 0301 	bic.w	r3, r3, #1
  40226a:	4638      	mov	r0, r7
  40226c:	f804 3c0b 	strb.w	r3, [r4, #-11]
  402270:	f7ff fea0 	bl	401fb4 <rt_timer_start>
  402274:	e7b5      	b.n	4021e2 <rt_timer_check+0x22>
  402276:	bf00      	nop
  402278:	20403e04 	.word	0x20403e04
  40227c:	20403b74 	.word	0x20403b74
  402280:	20403b70 	.word	0x20403b70

00402284 <rt_soft_timer_check>:
  402284:	e92d 43f7 	stmdb	sp!, {r0, r1, r2, r4, r5, r6, r7, r8, r9, lr}
  402288:	466e      	mov	r6, sp
  40228a:	e9cd 6600 	strd	r6, r6, [sp]
  40228e:	f000 f93f 	bl	402510 <rt_hw_interrupt_disable>
  402292:	4605      	mov	r5, r0
  402294:	f8df 90a8 	ldr.w	r9, [pc, #168]	@ 402340 <rt_soft_timer_check+0xbc>
  402298:	4f2a      	ldr	r7, [pc, #168]	@ (402344 <rt_soft_timer_check+0xc0>)
  40229a:	f8d9 4000 	ldr.w	r4, [r9]
  40229e:	454c      	cmp	r4, r9
  4022a0:	d009      	beq.n	4022b6 <rt_soft_timer_check+0x32>
  4022a2:	f7fe faff 	bl	4008a4 <rt_tick_get>
  4022a6:	69a3      	ldr	r3, [r4, #24]
  4022a8:	f1a4 0814 	sub.w	r8, r4, #20
  4022ac:	1ac0      	subs	r0, r0, r3
  4022ae:	f06f 4300 	mvn.w	r3, #2147483648	@ 0x80000000
  4022b2:	4298      	cmp	r0, r3
  4022b4:	d305      	bcc.n	4022c2 <rt_soft_timer_check+0x3e>
  4022b6:	4628      	mov	r0, r5
  4022b8:	f000 f92e 	bl	402518 <rt_hw_interrupt_enable>
  4022bc:	b003      	add	sp, #12
  4022be:	e8bd 83f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, pc}
  4022c2:	4b21      	ldr	r3, [pc, #132]	@ (402348 <rt_soft_timer_check+0xc4>)
  4022c4:	681b      	ldr	r3, [r3, #0]
  4022c6:	b10b      	cbz	r3, 4022cc <rt_soft_timer_check+0x48>
  4022c8:	4640      	mov	r0, r8
  4022ca:	4798      	blx	r3
  4022cc:	4640      	mov	r0, r8
  4022ce:	f7ff fe0d 	bl	401eec <_rt_timer_remove>
  4022d2:	f814 3c0b 	ldrb.w	r3, [r4, #-11]
  4022d6:	4628      	mov	r0, r5
  4022d8:	079a      	lsls	r2, r3, #30
  4022da:	bf5c      	itt	pl
  4022dc:	f023 0301 	bicpl.w	r3, r3, #1
  4022e0:	f804 3c0b 	strbpl.w	r3, [r4, #-11]
  4022e4:	9b00      	ldr	r3, [sp, #0]
  4022e6:	605c      	str	r4, [r3, #4]
  4022e8:	6023      	str	r3, [r4, #0]
  4022ea:	2300      	movs	r3, #0
  4022ec:	6066      	str	r6, [r4, #4]
  4022ee:	703b      	strb	r3, [r7, #0]
  4022f0:	9400      	str	r4, [sp, #0]
  4022f2:	f000 f911 	bl	402518 <rt_hw_interrupt_enable>
  4022f6:	e9d4 3002 	ldrd	r3, r0, [r4, #8]
  4022fa:	4798      	blx	r3
  4022fc:	4b13      	ldr	r3, [pc, #76]	@ (40234c <rt_soft_timer_check+0xc8>)
  4022fe:	681b      	ldr	r3, [r3, #0]
  402300:	b10b      	cbz	r3, 402306 <rt_soft_timer_check+0x82>
  402302:	4640      	mov	r0, r8
  402304:	4798      	blx	r3
  402306:	f000 f903 	bl	402510 <rt_hw_interrupt_disable>
  40230a:	2301      	movs	r3, #1
  40230c:	703b      	strb	r3, [r7, #0]
  40230e:	9b00      	ldr	r3, [sp, #0]
  402310:	4605      	mov	r5, r0
  402312:	42b3      	cmp	r3, r6
  402314:	d0c1      	beq.n	40229a <rt_soft_timer_check+0x16>
  402316:	e9d4 2300 	ldrd	r2, r3, [r4]
  40231a:	6053      	str	r3, [r2, #4]
  40231c:	6822      	ldr	r2, [r4, #0]
  40231e:	601a      	str	r2, [r3, #0]
  402320:	f814 3c0b 	ldrb.w	r3, [r4, #-11]
  402324:	e9c4 4400 	strd	r4, r4, [r4]
  402328:	f003 0203 	and.w	r2, r3, #3
  40232c:	2a03      	cmp	r2, #3
  40232e:	d1b4      	bne.n	40229a <rt_soft_timer_check+0x16>
  402330:	f023 0301 	bic.w	r3, r3, #1
  402334:	4640      	mov	r0, r8
  402336:	f804 3c0b 	strb.w	r3, [r4, #-11]
  40233a:	f7ff fe3b 	bl	401fb4 <rt_timer_start>
  40233e:	e7ac      	b.n	40229a <rt_soft_timer_check+0x16>
  402340:	20403dfc 	.word	0x20403dfc
  402344:	20403244 	.word	0x20403244
  402348:	20403b74 	.word	0x20403b74
  40234c:	20403b70 	.word	0x20403b70

00402350 <rt_thread_timer_entry>:
  402350:	b570      	push	{r4, r5, r6, lr}
  402352:	f06f 4600 	mvn.w	r6, #2147483648	@ 0x80000000
  402356:	4d0e      	ldr	r5, [pc, #56]	@ (402390 <rt_thread_timer_entry+0x40>)
  402358:	f000 f8da 	bl	402510 <rt_hw_interrupt_disable>
  40235c:	682b      	ldr	r3, [r5, #0]
  40235e:	42ab      	cmp	r3, r5
  402360:	d00a      	beq.n	402378 <rt_thread_timer_entry+0x28>
  402362:	699c      	ldr	r4, [r3, #24]
  402364:	f000 f8d8 	bl	402518 <rt_hw_interrupt_enable>
  402368:	f7fe fa9c 	bl	4008a4 <rt_tick_get>
  40236c:	1a20      	subs	r0, r4, r0
  40236e:	42b0      	cmp	r0, r6
  402370:	d20a      	bcs.n	402388 <rt_thread_timer_entry+0x38>
  402372:	f7ff fc37 	bl	401be4 <rt_thread_delay>
  402376:	e007      	b.n	402388 <rt_thread_timer_entry+0x38>
  402378:	f000 f8ce 	bl	402518 <rt_hw_interrupt_enable>
  40237c:	f7ff faf0 	bl	401960 <rt_thread_self>
  402380:	f7ff fb68 	bl	401a54 <rt_thread_suspend>
  402384:	f7ff f9a2 	bl	4016cc <rt_schedule>
  402388:	f7ff ff7c 	bl	402284 <rt_soft_timer_check>
  40238c:	e7e4      	b.n	402358 <rt_thread_timer_entry+0x8>
  40238e:	bf00      	nop
  402390:	20403dfc 	.word	0x20403dfc

00402394 <rt_system_timer_init>:
  402394:	4b01      	ldr	r3, [pc, #4]	@ (40239c <rt_system_timer_init+0x8>)
  402396:	e9c3 3300 	strd	r3, r3, [r3]
  40239a:	4770      	bx	lr
  40239c:	20403e04 	.word	0x20403e04

004023a0 <rt_system_timer_thread_init>:
  4023a0:	b51f      	push	{r0, r1, r2, r3, r4, lr}
  4023a2:	4b0c      	ldr	r3, [pc, #48]	@ (4023d4 <rt_system_timer_thread_init+0x34>)
  4023a4:	220a      	movs	r2, #10
  4023a6:	e9c3 3300 	strd	r3, r3, [r3]
  4023aa:	2304      	movs	r3, #4
  4023ac:	e9cd 3202 	strd	r3, r2, [sp, #8]
  4023b0:	f44f 7300 	mov.w	r3, #512	@ 0x200
  4023b4:	9301      	str	r3, [sp, #4]
  4023b6:	4b08      	ldr	r3, [pc, #32]	@ (4023d8 <rt_system_timer_thread_init+0x38>)
  4023b8:	4a08      	ldr	r2, [pc, #32]	@ (4023dc <rt_system_timer_thread_init+0x3c>)
  4023ba:	9300      	str	r3, [sp, #0]
  4023bc:	4908      	ldr	r1, [pc, #32]	@ (4023e0 <rt_system_timer_thread_init+0x40>)
  4023be:	2300      	movs	r3, #0
  4023c0:	4808      	ldr	r0, [pc, #32]	@ (4023e4 <rt_system_timer_thread_init+0x44>)
  4023c2:	f7ff fd5b 	bl	401e7c <rt_thread_init>
  4023c6:	4807      	ldr	r0, [pc, #28]	@ (4023e4 <rt_system_timer_thread_init+0x44>)
  4023c8:	b005      	add	sp, #20
  4023ca:	f85d eb04 	ldr.w	lr, [sp], #4
  4023ce:	f7ff bc59 	b.w	401c84 <rt_thread_startup>
  4023d2:	bf00      	nop
  4023d4:	20403dfc 	.word	0x20403dfc
  4023d8:	20403b78 	.word	0x20403b78
  4023dc:	00402351 	.word	0x00402351
  4023e0:	00402d53 	.word	0x00402d53
  4023e4:	20403d78 	.word	0x20403d78

004023e8 <handle_exception>:
  4023e8:	b538      	push	{r3, r4, r5, lr}
  4023ea:	4604      	mov	r4, r0
  4023ec:	1d01      	adds	r1, r0, #4
  4023ee:	2244      	movs	r2, #68	@ 0x44
  4023f0:	f100 0528 	add.w	r5, r0, #40	@ 0x28
  4023f4:	4819      	ldr	r0, [pc, #100]	@ (40245c <handle_exception+0x74>)
  4023f6:	f000 f961 	bl	4026bc <memcpy>
  4023fa:	4b19      	ldr	r3, [pc, #100]	@ (402460 <handle_exception+0x78>)
  4023fc:	f104 0248 	add.w	r2, r4, #72	@ 0x48
  402400:	601a      	str	r2, [r3, #0]
  402402:	6c62      	ldr	r2, [r4, #68]	@ 0x44
  402404:	0592      	lsls	r2, r2, #22
  402406:	f04f 0205 	mov.w	r2, #5
  40240a:	bf44      	itt	mi
  40240c:	344c      	addmi	r4, #76	@ 0x4c
  40240e:	601c      	strmi	r4, [r3, #0]
  402410:	4b14      	ldr	r3, [pc, #80]	@ (402464 <handle_exception+0x7c>)
  402412:	701a      	strb	r2, [r3, #0]
  402414:	f04f 22e0 	mov.w	r2, #3758153728	@ 0xe000e000
  402418:	4b13      	ldr	r3, [pc, #76]	@ (402468 <handle_exception+0x80>)
  40241a:	f8d2 1d28 	ldr.w	r1, [r2, #3368]	@ 0xd28
  40241e:	6019      	str	r1, [r3, #0]
  402420:	f8d2 1d2c 	ldr.w	r1, [r2, #3372]	@ 0xd2c
  402424:	6059      	str	r1, [r3, #4]
  402426:	f8d2 1d34 	ldr.w	r1, [r2, #3380]	@ 0xd34
  40242a:	6099      	str	r1, [r3, #8]
  40242c:	f8d2 1d38 	ldr.w	r1, [r2, #3384]	@ 0xd38
  402430:	60d9      	str	r1, [r3, #12]
  402432:	f8d2 2d24 	ldr.w	r2, [r2, #3364]	@ 0xd24
  402436:	611a      	str	r2, [r3, #16]
  402438:	4b0c      	ldr	r3, [pc, #48]	@ (40246c <handle_exception+0x84>)
  40243a:	681b      	ldr	r3, [r3, #0]
  40243c:	b943      	cbnz	r3, 402450 <handle_exception+0x68>
  40243e:	f7fe fd09 	bl	400e54 <rt_show_sys_info>
  402442:	f7fe f85d 	bl	400500 <HAL_LCPU_ASSERT_INFO_set>
  402446:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
  40244a:	2001      	movs	r0, #1
  40244c:	f7fe b860 	b.w	400510 <HAL_LPAON_WakeCore>
  402450:	4628      	mov	r0, r5
  402452:	4798      	blx	r3
  402454:	2800      	cmp	r0, #0
  402456:	d1f2      	bne.n	40243e <handle_exception+0x56>
  402458:	bd38      	pop	{r3, r4, r5, pc}
  40245a:	bf00      	nop
  40245c:	20403e28 	.word	0x20403e28
  402460:	20403e24 	.word	0x20403e24
  402464:	20403e20 	.word	0x20403e20
  402468:	20403e0c 	.word	0x20403e0c
  40246c:	20403e6c 	.word	0x20403e6c

00402470 <rt_hw_stack_init>:
  402470:	3204      	adds	r2, #4
  402472:	f022 0207 	bic.w	r2, r2, #7
  402476:	b570      	push	{r4, r5, r6, lr}
  402478:	4604      	mov	r4, r0
  40247a:	f1a2 0044 	sub.w	r0, r2, #68	@ 0x44
  40247e:	4605      	mov	r5, r0
  402480:	4e0a      	ldr	r6, [pc, #40]	@ (4024ac <rt_hw_stack_init+0x3c>)
  402482:	f845 6b04 	str.w	r6, [r5], #4
  402486:	42aa      	cmp	r2, r5
  402488:	d1fb      	bne.n	402482 <rt_hw_stack_init+0x12>
  40248a:	f842 1c20 	str.w	r1, [r2, #-32]
  40248e:	2100      	movs	r1, #0
  402490:	e942 3403 	strd	r3, r4, [r2, #-12]
  402494:	f04f 7380 	mov.w	r3, #16777216	@ 0x1000000
  402498:	e942 1107 	strd	r1, r1, [r2, #-28]
  40249c:	e942 1105 	strd	r1, r1, [r2, #-20]
  4024a0:	f842 3c04 	str.w	r3, [r2, #-4]
  4024a4:	f842 1c44 	str.w	r1, [r2, #-68]
  4024a8:	bd70      	pop	{r4, r5, r6, pc}
  4024aa:	bf00      	nop
  4024ac:	deadbeef 	.word	0xdeadbeef

004024b0 <rt_hw_set_stack_limit>:
  4024b0:	6001      	str	r1, [r0, #0]
  4024b2:	4770      	bx	lr

004024b4 <rt_hw_exception_install>:
  4024b4:	4b01      	ldr	r3, [pc, #4]	@ (4024bc <rt_hw_exception_install+0x8>)
  4024b6:	6018      	str	r0, [r3, #0]
  4024b8:	4770      	bx	lr
  4024ba:	bf00      	nop
  4024bc:	20403e6c 	.word	0x20403e6c

004024c0 <rt_hw_hard_fault_exception>:
  4024c0:	b508      	push	{r3, lr}
  4024c2:	f7ff ff91 	bl	4023e8 <handle_exception>
  4024c6:	e7fe      	b.n	4024c6 <rt_hw_hard_fault_exception+0x6>

004024c8 <rt_hw_mem_manage_exception>:
  4024c8:	b508      	push	{r3, lr}
  4024ca:	f7ff ff8d 	bl	4023e8 <handle_exception>
  4024ce:	e7fe      	b.n	4024ce <rt_hw_mem_manage_exception+0x6>

004024d0 <rt_hw_do_fatal_error>:
  4024d0:	b510      	push	{r4, lr}
  4024d2:	4b0c      	ldr	r3, [pc, #48]	@ (402504 <rt_hw_do_fatal_error+0x34>)
  4024d4:	4601      	mov	r1, r0
  4024d6:	781a      	ldrb	r2, [r3, #0]
  4024d8:	b992      	cbnz	r2, 402500 <rt_hw_do_fatal_error+0x30>
  4024da:	2401      	movs	r4, #1
  4024dc:	701c      	strb	r4, [r3, #0]
  4024de:	4b0a      	ldr	r3, [pc, #40]	@ (402508 <rt_hw_do_fatal_error+0x38>)
  4024e0:	f100 0248 	add.w	r2, r0, #72	@ 0x48
  4024e4:	601a      	str	r2, [r3, #0]
  4024e6:	4809      	ldr	r0, [pc, #36]	@ (40250c <rt_hw_do_fatal_error+0x3c>)
  4024e8:	2244      	movs	r2, #68	@ 0x44
  4024ea:	f000 f8e7 	bl	4026bc <memcpy>
  4024ee:	f7fe fc5d 	bl	400dac <rt_interrupt_get_nest>
  4024f2:	f7fe f805 	bl	400500 <HAL_LCPU_ASSERT_INFO_set>
  4024f6:	4620      	mov	r0, r4
  4024f8:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
  4024fc:	f7fe b808 	b.w	400510 <HAL_LPAON_WakeCore>
  402500:	e7fe      	b.n	402500 <rt_hw_do_fatal_error+0x30>
  402502:	bf00      	nop
  402504:	20403e20 	.word	0x20403e20
  402508:	20403e24 	.word	0x20403e24
  40250c:	20403e28 	.word	0x20403e28

00402510 <rt_hw_interrupt_disable>:
  402510:	f3ef 8010 	mrs	r0, PRIMASK
  402514:	b672      	cpsid	i
  402516:	4770      	bx	lr

00402518 <rt_hw_interrupt_enable>:
  402518:	f380 8810 	msr	PRIMASK, r0
  40251c:	4770      	bx	lr

0040251e <rt_hw_context_switch>:
  40251e:	bf40      	sev
  402520:	4a5f      	ldr	r2, [pc, #380]	@ (4026a0 <rt_hw_fatal_error+0x44>)
  402522:	6813      	ldr	r3, [r2, #0]
  402524:	2b01      	cmp	r3, #1
  402526:	d004      	beq.n	402532 <_reswitch>
  402528:	f04f 0301 	mov.w	r3, #1
  40252c:	6013      	str	r3, [r2, #0]
  40252e:	4a5d      	ldr	r2, [pc, #372]	@ (4026a4 <rt_hw_fatal_error+0x48>)
  402530:	6010      	str	r0, [r2, #0]

00402532 <_reswitch>:
  402532:	4a5d      	ldr	r2, [pc, #372]	@ (4026a8 <rt_hw_fatal_error+0x4c>)
  402534:	6011      	str	r1, [r2, #0]
  402536:	485d      	ldr	r0, [pc, #372]	@ (4026ac <rt_hw_fatal_error+0x50>)
  402538:	f04f 5180 	mov.w	r1, #268435456	@ 0x10000000
  40253c:	6001      	str	r1, [r0, #0]
  40253e:	4770      	bx	lr

00402540 <PendSV_Handler>:
  402540:	f3ef 8210 	mrs	r2, PRIMASK
  402544:	b672      	cpsid	i
  402546:	4856      	ldr	r0, [pc, #344]	@ (4026a0 <rt_hw_fatal_error+0x44>)
  402548:	6801      	ldr	r1, [r0, #0]
  40254a:	b1c9      	cbz	r1, 402580 <pendsv_exit>
  40254c:	f04f 0100 	mov.w	r1, #0
  402550:	6001      	str	r1, [r0, #0]
  402552:	4854      	ldr	r0, [pc, #336]	@ (4026a4 <rt_hw_fatal_error+0x48>)
  402554:	6801      	ldr	r1, [r0, #0]
  402556:	b149      	cbz	r1, 40256c <switch_to_thread>
  402558:	f3ef 8109 	mrs	r1, PSP
  40255c:	e921 0ff0 	stmdb	r1!, {r4, r5, r6, r7, r8, r9, sl, fp}
  402560:	f3ef 840b 	mrs	r4, PSPLIM
  402564:	f841 4d04 	str.w	r4, [r1, #-4]!
  402568:	6800      	ldr	r0, [r0, #0]
  40256a:	6001      	str	r1, [r0, #0]

0040256c <switch_to_thread>:
  40256c:	494e      	ldr	r1, [pc, #312]	@ (4026a8 <rt_hw_fatal_error+0x4c>)
  40256e:	6809      	ldr	r1, [r1, #0]
  402570:	6809      	ldr	r1, [r1, #0]
  402572:	c910      	ldmia	r1!, {r4}
  402574:	f384 880b 	msr	PSPLIM, r4
  402578:	e8b1 0ff0 	ldmia.w	r1!, {r4, r5, r6, r7, r8, r9, sl, fp}
  40257c:	f381 8809 	msr	PSP, r1

00402580 <pendsv_exit>:
  402580:	f382 8810 	msr	PRIMASK, r2
  402584:	f04e 0e04 	orr.w	lr, lr, #4
  402588:	4770      	bx	lr

0040258a <rt_hw_cfg_pendsv_pri>:
  40258a:	4849      	ldr	r0, [pc, #292]	@ (4026b0 <rt_hw_fatal_error+0x54>)
  40258c:	f44f 017f 	mov.w	r1, #16711680	@ 0xff0000
  402590:	f8d0 2000 	ldr.w	r2, [r0]
  402594:	ea41 0102 	orr.w	r1, r1, r2
  402598:	6001      	str	r1, [r0, #0]
  40259a:	4770      	bx	lr

0040259c <rt_hw_context_switch_to>:
  40259c:	4942      	ldr	r1, [pc, #264]	@ (4026a8 <rt_hw_fatal_error+0x4c>)
  40259e:	6008      	str	r0, [r1, #0]
  4025a0:	4940      	ldr	r1, [pc, #256]	@ (4026a4 <rt_hw_fatal_error+0x48>)
  4025a2:	f04f 0000 	mov.w	r0, #0
  4025a6:	6008      	str	r0, [r1, #0]
  4025a8:	493d      	ldr	r1, [pc, #244]	@ (4026a0 <rt_hw_fatal_error+0x44>)
  4025aa:	f04f 0001 	mov.w	r0, #1
  4025ae:	6008      	str	r0, [r1, #0]
  4025b0:	483f      	ldr	r0, [pc, #252]	@ (4026b0 <rt_hw_fatal_error+0x54>)
  4025b2:	f44f 017f 	mov.w	r1, #16711680	@ 0xff0000
  4025b6:	f8d0 2000 	ldr.w	r2, [r0]
  4025ba:	ea41 0102 	orr.w	r1, r1, r2
  4025be:	6001      	str	r1, [r0, #0]
  4025c0:	483a      	ldr	r0, [pc, #232]	@ (4026ac <rt_hw_fatal_error+0x50>)
  4025c2:	f04f 5180 	mov.w	r1, #268435456	@ 0x10000000
  4025c6:	6001      	str	r1, [r0, #0]
  4025c8:	483a      	ldr	r0, [pc, #232]	@ (4026b4 <rt_hw_fatal_error+0x58>)
  4025ca:	6800      	ldr	r0, [r0, #0]
  4025cc:	6800      	ldr	r0, [r0, #0]
  4025ce:	bf00      	nop
  4025d0:	f380 8808 	msr	MSP, r0
  4025d4:	b661      	cpsie	f
  4025d6:	b662      	cpsie	i

004025d8 <rt_hw_interrupt_thread_switch>:
  4025d8:	4770      	bx	lr
  4025da:	bf00      	nop

004025dc <rt_hw_cpu_idle>:
  4025dc:	bf20      	wfe
  4025de:	4770      	bx	lr

004025e0 <HardFault_Handler>:
  4025e0:	f3ef 8008 	mrs	r0, MSP
  4025e4:	f01e 0f04 	tst.w	lr, #4
  4025e8:	d001      	beq.n	4025ee <_get_sp_done>
  4025ea:	f3ef 8009 	mrs	r0, PSP

004025ee <_get_sp_done>:
  4025ee:	e920 0ff0 	stmdb	r0!, {r4, r5, r6, r7, r8, r9, sl, fp}
  4025f2:	f3ef 840b 	mrs	r4, PSPLIM
  4025f6:	f840 4d04 	str.w	r4, [r0, #-4]!
  4025fa:	f840 ed04 	str.w	lr, [r0, #-4]!
  4025fe:	f01e 0f04 	tst.w	lr, #4
  402602:	d002      	beq.n	40260a <_update_msp>
  402604:	f380 8809 	msr	PSP, r0
  402608:	e001      	b.n	40260e <_update_done>

0040260a <_update_msp>:
  40260a:	f380 8808 	msr	MSP, r0

0040260e <_update_done>:
  40260e:	b500      	push	{lr}
  402610:	f7ff ff56 	bl	4024c0 <rt_hw_hard_fault_exception>
  402614:	f85d eb04 	ldr.w	lr, [sp], #4
  402618:	f04e 0e04 	orr.w	lr, lr, #4
  40261c:	4770      	bx	lr

0040261e <MemManage_Handler>:
  40261e:	f3ef 8008 	mrs	r0, MSP
  402622:	f01e 0f04 	tst.w	lr, #4
  402626:	d001      	beq.n	40262c <_mm_get_sp_done>
  402628:	f3ef 8009 	mrs	r0, PSP

0040262c <_mm_get_sp_done>:
  40262c:	e920 0ff0 	stmdb	r0!, {r4, r5, r6, r7, r8, r9, sl, fp}
  402630:	f3ef 840b 	mrs	r4, PSPLIM
  402634:	f840 4d04 	str.w	r4, [r0, #-4]!
  402638:	f840 ed04 	str.w	lr, [r0, #-4]!
  40263c:	f01e 0f04 	tst.w	lr, #4
  402640:	d002      	beq.n	402648 <_mm_update_msp>
  402642:	f380 8809 	msr	PSP, r0
  402646:	e001      	b.n	40264c <_mm_update_done>

00402648 <_mm_update_msp>:
  402648:	f380 8808 	msr	MSP, r0

0040264c <_mm_update_done>:
  40264c:	b500      	push	{lr}
  40264e:	f7ff ff3b 	bl	4024c8 <rt_hw_mem_manage_exception>
  402652:	f85d eb04 	ldr.w	lr, [sp], #4
  402656:	f04e 0e04 	orr.w	lr, lr, #4
  40265a:	4770      	bx	lr

0040265c <rt_hw_fatal_error>:
  40265c:	b410      	push	{r4}
  40265e:	f3ef 8403 	mrs	r4, PSR
  402662:	b410      	push	{r4}
  402664:	467c      	mov	r4, pc
  402666:	b500      	push	{lr}
  402668:	b500      	push	{lr}
  40266a:	f84d cd04 	str.w	ip, [sp, #-4]!
  40266e:	b40f      	push	{r0, r1, r2, r3}
  402670:	9c08      	ldr	r4, [sp, #32]
  402672:	e92d 0ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp}
  402676:	f3ef 840b 	mrs	r4, PSPLIM
  40267a:	b410      	push	{r4}
  40267c:	4668      	mov	r0, sp
  40267e:	f7ff ff27 	bl	4024d0 <rt_hw_do_fatal_error>
  402682:	bc10      	pop	{r4}
  402684:	f384 880b 	msr	PSPLIM, r4
  402688:	e8bd 0ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp}
  40268c:	bc0f      	pop	{r0, r1, r2, r3}
  40268e:	f85d cb04 	ldr.w	ip, [sp], #4
  402692:	f85d eb04 	ldr.w	lr, [sp], #4
  402696:	bc10      	pop	{r4}
  402698:	bc10      	pop	{r4}
  40269a:	bc10      	pop	{r4}
  40269c:	4770      	bx	lr
  40269e:	0000      	.short	0x0000
  4026a0:	20403e70 	.word	0x20403e70
  4026a4:	20403e78 	.word	0x20403e78
  4026a8:	20403e74 	.word	0x20403e74
  4026ac:	e000ed04 	.word	0xe000ed04
  4026b0:	e000ed20 	.word	0xe000ed20
  4026b4:	e000ed08 	.word	0xe000ed08

004026b8 <libc_system_init>:
  4026b8:	2000      	movs	r0, #0
  4026ba:	4770      	bx	lr

004026bc <memcpy>:
  4026bc:	4684      	mov	ip, r0
  4026be:	ea41 0300 	orr.w	r3, r1, r0
  4026c2:	f013 0303 	ands.w	r3, r3, #3
  4026c6:	d149      	bne.n	40275c <memcpy+0xa0>
  4026c8:	3a40      	subs	r2, #64	@ 0x40
  4026ca:	d323      	bcc.n	402714 <memcpy+0x58>
  4026cc:	680b      	ldr	r3, [r1, #0]
  4026ce:	6003      	str	r3, [r0, #0]
  4026d0:	684b      	ldr	r3, [r1, #4]
  4026d2:	6043      	str	r3, [r0, #4]
  4026d4:	688b      	ldr	r3, [r1, #8]
  4026d6:	6083      	str	r3, [r0, #8]
  4026d8:	68cb      	ldr	r3, [r1, #12]
  4026da:	60c3      	str	r3, [r0, #12]
  4026dc:	690b      	ldr	r3, [r1, #16]
  4026de:	6103      	str	r3, [r0, #16]
  4026e0:	694b      	ldr	r3, [r1, #20]
  4026e2:	6143      	str	r3, [r0, #20]
  4026e4:	698b      	ldr	r3, [r1, #24]
  4026e6:	6183      	str	r3, [r0, #24]
  4026e8:	69cb      	ldr	r3, [r1, #28]
  4026ea:	61c3      	str	r3, [r0, #28]
  4026ec:	6a0b      	ldr	r3, [r1, #32]
  4026ee:	6203      	str	r3, [r0, #32]
  4026f0:	6a4b      	ldr	r3, [r1, #36]	@ 0x24
  4026f2:	6243      	str	r3, [r0, #36]	@ 0x24
  4026f4:	6a8b      	ldr	r3, [r1, #40]	@ 0x28
  4026f6:	6283      	str	r3, [r0, #40]	@ 0x28
  4026f8:	6acb      	ldr	r3, [r1, #44]	@ 0x2c
  4026fa:	62c3      	str	r3, [r0, #44]	@ 0x2c
  4026fc:	6b0b      	ldr	r3, [r1, #48]	@ 0x30
  4026fe:	6303      	str	r3, [r0, #48]	@ 0x30
  402700:	6b4b      	ldr	r3, [r1, #52]	@ 0x34
  402702:	6343      	str	r3, [r0, #52]	@ 0x34
  402704:	6b8b      	ldr	r3, [r1, #56]	@ 0x38
  402706:	6383      	str	r3, [r0, #56]	@ 0x38
  402708:	6bcb      	ldr	r3, [r1, #60]	@ 0x3c
  40270a:	63c3      	str	r3, [r0, #60]	@ 0x3c
  40270c:	3040      	adds	r0, #64	@ 0x40
  40270e:	3140      	adds	r1, #64	@ 0x40
  402710:	3a40      	subs	r2, #64	@ 0x40
  402712:	d2db      	bcs.n	4026cc <memcpy+0x10>
  402714:	3230      	adds	r2, #48	@ 0x30
  402716:	d30b      	bcc.n	402730 <memcpy+0x74>
  402718:	680b      	ldr	r3, [r1, #0]
  40271a:	6003      	str	r3, [r0, #0]
  40271c:	684b      	ldr	r3, [r1, #4]
  40271e:	6043      	str	r3, [r0, #4]
  402720:	688b      	ldr	r3, [r1, #8]
  402722:	6083      	str	r3, [r0, #8]
  402724:	68cb      	ldr	r3, [r1, #12]
  402726:	60c3      	str	r3, [r0, #12]
  402728:	3010      	adds	r0, #16
  40272a:	3110      	adds	r1, #16
  40272c:	3a10      	subs	r2, #16
  40272e:	d2f3      	bcs.n	402718 <memcpy+0x5c>
  402730:	320c      	adds	r2, #12
  402732:	d305      	bcc.n	402740 <memcpy+0x84>
  402734:	f851 3b04 	ldr.w	r3, [r1], #4
  402738:	f840 3b04 	str.w	r3, [r0], #4
  40273c:	3a04      	subs	r2, #4
  40273e:	d2f9      	bcs.n	402734 <memcpy+0x78>
  402740:	3204      	adds	r2, #4
  402742:	d008      	beq.n	402756 <memcpy+0x9a>
  402744:	07d2      	lsls	r2, r2, #31
  402746:	bf1c      	itt	ne
  402748:	f811 3b01 	ldrbne.w	r3, [r1], #1
  40274c:	f800 3b01 	strbne.w	r3, [r0], #1
  402750:	d301      	bcc.n	402756 <memcpy+0x9a>
  402752:	880b      	ldrh	r3, [r1, #0]
  402754:	8003      	strh	r3, [r0, #0]
  402756:	4660      	mov	r0, ip
  402758:	4770      	bx	lr
  40275a:	bf00      	nop
  40275c:	2a08      	cmp	r2, #8
  40275e:	d313      	bcc.n	402788 <memcpy+0xcc>
  402760:	078b      	lsls	r3, r1, #30
  402762:	d0b1      	beq.n	4026c8 <memcpy+0xc>
  402764:	f010 0303 	ands.w	r3, r0, #3
  402768:	d0ae      	beq.n	4026c8 <memcpy+0xc>
  40276a:	f1c3 0304 	rsb	r3, r3, #4
  40276e:	1ad2      	subs	r2, r2, r3
  402770:	07db      	lsls	r3, r3, #31
  402772:	bf1c      	itt	ne
  402774:	f811 3b01 	ldrbne.w	r3, [r1], #1
  402778:	f800 3b01 	strbne.w	r3, [r0], #1
  40277c:	d3a4      	bcc.n	4026c8 <memcpy+0xc>
  40277e:	f831 3b02 	ldrh.w	r3, [r1], #2
  402782:	f820 3b02 	strh.w	r3, [r0], #2
  402786:	e79f      	b.n	4026c8 <memcpy+0xc>
  402788:	3a04      	subs	r2, #4
  40278a:	d3d9      	bcc.n	402740 <memcpy+0x84>
  40278c:	3a01      	subs	r2, #1
  40278e:	f811 3b01 	ldrb.w	r3, [r1], #1
  402792:	f800 3b01 	strb.w	r3, [r0], #1
  402796:	d2f9      	bcs.n	40278c <memcpy+0xd0>
  402798:	780b      	ldrb	r3, [r1, #0]
  40279a:	7003      	strb	r3, [r0, #0]
  40279c:	784b      	ldrb	r3, [r1, #1]
  40279e:	7043      	strb	r3, [r0, #1]
  4027a0:	788b      	ldrb	r3, [r1, #2]
  4027a2:	7083      	strb	r3, [r0, #2]
  4027a4:	4660      	mov	r0, ip
  4027a6:	4770      	bx	lr
  4027a8:	6c5f7673 	.word	0x6c5f7673
  4027ac:	5f757063 	.word	0x5f757063
  4027b0:	00707061 	.word	0x00707061
  4027b4:	64695f71 	.word	0x64695f71
  4027b8:	203c2078 	.word	0x203c2078
  4027bc:	5f435049 	.word	0x5f435049
  4027c0:	515f5748 	.word	0x515f5748
  4027c4:	45554555 	.word	0x45554555
  4027c8:	4d554e5f 	.word	0x4d554e5f
  4027cc:	69616d00 	.word	0x69616d00
  4027d0:	6974006e 	.word	0x6974006e
  4027d4:	3d212064 	.word	0x3d212064
  4027d8:	5f545220 	.word	0x5f545220
  4027dc:	4c4c554e 	.word	0x4c4c554e
  4027e0:	64697400 	.word	0x64697400
  4027e4:	7300656c 	.word	0x7300656c
  4027e8:	21206d65 	.word	0x21206d65
  4027ec:	5452203d 	.word	0x5452203d
  4027f0:	4c554e5f 	.word	0x4c554e5f
  4027f4:	6176004c 	.word	0x6176004c
  4027f8:	2065756c 	.word	0x2065756c
  4027fc:	7830203c 	.word	0x7830203c
  402800:	30303031 	.word	0x30303031
  402804:	72005530 	.word	0x72005530
  402808:	626f5f74 	.word	0x626f5f74
  40280c:	7463656a 	.word	0x7463656a
  402810:	7465675f 	.word	0x7465675f
  402814:	7079745f 	.word	0x7079745f
  402818:	73262865 	.word	0x73262865
  40281c:	3e2d6d65 	.word	0x3e2d6d65
  402820:	65726170 	.word	0x65726170
  402824:	702e746e 	.word	0x702e746e
  402828:	6e657261 	.word	0x6e657261
  40282c:	3d202974 	.word	0x3d202974
  402830:	5452203d 	.word	0x5452203d
  402834:	6a624f5f 	.word	0x6a624f5f
  402838:	5f746365 	.word	0x5f746365
  40283c:	73616c43 	.word	0x73616c43
  402840:	65535f73 	.word	0x65535f73
  402844:	6870616d 	.word	0x6870616d
  402848:	0065726f 	.word	0x0065726f
  40284c:	6f5f7472 	.word	0x6f5f7472
  402850:	63656a62 	.word	0x63656a62
  402854:	73695f74 	.word	0x73695f74
  402858:	7379735f 	.word	0x7379735f
  40285c:	6f6d6574 	.word	0x6f6d6574
  402860:	63656a62 	.word	0x63656a62
  402864:	73262874 	.word	0x73262874
  402868:	3e2d6d65 	.word	0x3e2d6d65
  40286c:	65726170 	.word	0x65726170
  402870:	702e746e 	.word	0x702e746e
  402874:	6e657261 	.word	0x6e657261
  402878:	72002974 	.word	0x72002974
  40287c:	6e695f74 	.word	0x6e695f74
  402880:	72726574 	.word	0x72726574
  402884:	5f747075 	.word	0x5f747075
  402888:	7473656e 	.word	0x7473656e
  40288c:	30203e20 	.word	0x30203e20
  402890:	6d656d00 	.word	0x6d656d00
  402894:	203d3e20 	.word	0x203d3e20
  402898:	70616568 	.word	0x70616568
  40289c:	7274705f 	.word	0x7274705f
  4028a0:	6d656d00 	.word	0x6d656d00
  4028a4:	68203c20 	.word	0x68203c20
  4028a8:	5f706165 	.word	0x5f706165
  4028ac:	00646e65 	.word	0x00646e65
  4028b0:	2d6d656d 	.word	0x2d6d656d
  4028b4:	6573753e 	.word	0x6573753e
  4028b8:	3d3d2064 	.word	0x3d3d2064
  4028bc:	4d454d20 	.word	0x4d454d20
  4028c0:	554e555f 	.word	0x554e555f
  4028c4:	68004553 	.word	0x68004553
  4028c8:	00706165 	.word	0x00706165
  4028cc:	454d2828 	.word	0x454d2828
  4028d0:	4e555f4d 	.word	0x4e555f4d
  4028d4:	20455355 	.word	0x20455355
  4028d8:	6d203d3d 	.word	0x6d203d3d
  4028dc:	3e2d6d65 	.word	0x3e2d6d65
  4028e0:	64657375 	.word	0x64657375
  4028e4:	7c7c2029 	.word	0x7c7c2029
  4028e8:	454d2820 	.word	0x454d2820
  4028ec:	53555f4d 	.word	0x53555f4d
  4028f0:	3d204445 	.word	0x3d204445
  4028f4:	656d203d 	.word	0x656d203d
  4028f8:	753e2d6d 	.word	0x753e2d6d
  4028fc:	29646573 	.word	0x29646573
  402900:	26262029 	.word	0x26262029
  402904:	45482820 	.word	0x45482820
  402908:	4d5f5041 	.word	0x4d5f5041
  40290c:	43494741 	.word	0x43494741
  402910:	203d3d20 	.word	0x203d3d20
  402914:	2d6d656d 	.word	0x2d6d656d
  402918:	67616d3e 	.word	0x67616d3e
  40291c:	20296369 	.word	0x20296369
  402920:	28202626 	.word	0x28202626
  402924:	50414548 	.word	0x50414548
  402928:	47414d5f 	.word	0x47414d5f
  40292c:	3d204349 	.word	0x3d204349
  402930:	656d203d 	.word	0x656d203d
  402934:	6e3e2d6d 	.word	0x6e3e2d6d
  402938:	2d747865 	.word	0x2d747865
  40293c:	67616d3e 	.word	0x67616d3e
  402940:	00296369 	.word	0x00296369
  402944:	666c2828 	.word	0x666c2828
  402948:	20656572 	.word	0x20656572
  40294c:	68203d3d 	.word	0x68203d3d
  402950:	5f706165 	.word	0x5f706165
  402954:	29646e65 	.word	0x29646e65
  402958:	207c7c20 	.word	0x207c7c20
  40295c:	4d454d28 	.word	0x4d454d28
  402960:	554e555f 	.word	0x554e555f
  402964:	3d204553 	.word	0x3d204553
  402968:	666c203d 	.word	0x666c203d
  40296c:	2d656572 	.word	0x2d656572
  402970:	6573753e 	.word	0x6573753e
  402974:	00292964 	.word	0x00292964
  402978:	5f747228 	.word	0x5f747228
  40297c:	746e6975 	.word	0x746e6975
  402980:	745f3233 	.word	0x745f3233
  402984:	6d656d29 	.word	0x6d656d29
  402988:	53202b20 	.word	0x53202b20
  40298c:	4f455a49 	.word	0x4f455a49
  402990:	54535f46 	.word	0x54535f46
  402994:	54435552 	.word	0x54435552
  402998:	4d454d5f 	.word	0x4d454d5f
  40299c:	73202b20 	.word	0x73202b20
  4029a0:	20657a69 	.word	0x20657a69
  4029a4:	28203d3c 	.word	0x28203d3c
  4029a8:	755f7472 	.word	0x755f7472
  4029ac:	33746e69 	.word	0x33746e69
  4029b0:	29745f32 	.word	0x29745f32
  4029b4:	70616568 	.word	0x70616568
  4029b8:	646e655f 	.word	0x646e655f
  4029bc:	74722800 	.word	0x74722800
  4029c0:	6e69755f 	.word	0x6e69755f
  4029c4:	5f323374 	.word	0x5f323374
  4029c8:	28282974 	.word	0x28282974
  4029cc:	755f7472 	.word	0x755f7472
  4029d0:	38746e69 	.word	0x38746e69
  4029d4:	2a20745f 	.word	0x2a20745f
  4029d8:	6d656d29 	.word	0x6d656d29
  4029dc:	53202b20 	.word	0x53202b20
  4029e0:	4f455a49 	.word	0x4f455a49
  4029e4:	54535f46 	.word	0x54535f46
  4029e8:	54435552 	.word	0x54435552
  4029ec:	4d454d5f 	.word	0x4d454d5f
  4029f0:	20252029 	.word	0x20252029
  4029f4:	415f5452 	.word	0x415f5452
  4029f8:	4e47494c 	.word	0x4e47494c
  4029fc:	5a49535f 	.word	0x5a49535f
  402a00:	3d3d2045 	.word	0x3d3d2045
  402a04:	28003020 	.word	0x28003020
  402a08:	74722828 	.word	0x74722828
  402a0c:	6e69755f 	.word	0x6e69755f
  402a10:	5f323374 	.word	0x5f323374
  402a14:	656d2974 	.word	0x656d2974
  402a18:	2620296d 	.word	0x2620296d
  402a1c:	54522820 	.word	0x54522820
  402a20:	494c415f 	.word	0x494c415f
  402a24:	535f4e47 	.word	0x535f4e47
  402a28:	20455a49 	.word	0x20455a49
  402a2c:	2931202d 	.word	0x2931202d
  402a30:	3d3d2029 	.word	0x3d3d2029
  402a34:	28003020 	.word	0x28003020
  402a38:	74722828 	.word	0x74722828
  402a3c:	6e69755f 	.word	0x6e69755f
  402a40:	5f323374 	.word	0x5f323374
  402a44:	6d722974 	.word	0x6d722974
  402a48:	20296d65 	.word	0x20296d65
  402a4c:	52282026 	.word	0x52282026
  402a50:	4c415f54 	.word	0x4c415f54
  402a54:	5f4e4749 	.word	0x5f4e4749
  402a58:	455a4953 	.word	0x455a4953
  402a5c:	31202d20 	.word	0x31202d20
  402a60:	3d202929 	.word	0x3d202929
  402a64:	0030203d 	.word	0x0030203d
  402a68:	6d656d72 	.word	0x6d656d72
  402a6c:	203d3e20 	.word	0x203d3e20
  402a70:	696f7628 	.word	0x696f7628
  402a74:	292a2064 	.word	0x292a2064
  402a78:	70616568 	.word	0x70616568
  402a7c:	7274705f 	.word	0x7274705f
  402a80:	20262620 	.word	0x20262620
  402a84:	6d656d72 	.word	0x6d656d72
  402a88:	28203c20 	.word	0x28203c20
  402a8c:	64696f76 	.word	0x64696f76
  402a90:	68292a20 	.word	0x68292a20
  402a94:	5f706165 	.word	0x5f706165
  402a98:	00646e65 	.word	0x00646e65
  402a9c:	5f4d454d 	.word	0x5f4d454d
  402aa0:	44455355 	.word	0x44455355
  402aa4:	203d3d20 	.word	0x203d3d20
  402aa8:	2d6d656d 	.word	0x2d6d656d
  402aac:	6573753e 	.word	0x6573753e
  402ab0:	656d0064 	.word	0x656d0064
  402ab4:	6d3e2d6d 	.word	0x6d3e2d6d
  402ab8:	63696761 	.word	0x63696761
  402abc:	203d3d20 	.word	0x203d3d20
  402ac0:	50414548 	.word	0x50414548
  402ac4:	47414d5f 	.word	0x47414d5f
  402ac8:	48004349 	.word	0x48004349
  402acc:	5f504145 	.word	0x5f504145
  402ad0:	4947414d 	.word	0x4947414d
  402ad4:	3d3d2043 	.word	0x3d3d2043
  402ad8:	6d656d20 	.word	0x6d656d20
  402adc:	656e3e2d 	.word	0x656e3e2d
  402ae0:	3e2d7478 	.word	0x3e2d7478
  402ae4:	6967616d 	.word	0x6967616d
  402ae8:	6e690063 	.word	0x6e690063
  402aec:	6d726f66 	.word	0x6d726f66
  402af0:	6f697461 	.word	0x6f697461
  402af4:	3d21206e 	.word	0x3d21206e
  402af8:	5f545220 	.word	0x5f545220
  402afc:	4c4c554e 	.word	0x4c4c554e
  402b00:	6a626f00 	.word	0x6a626f00
  402b04:	203d2120 	.word	0x203d2120
  402b08:	656a626f 	.word	0x656a626f
  402b0c:	6f007463 	.word	0x6f007463
  402b10:	63656a62 	.word	0x63656a62
  402b14:	3d212074 	.word	0x3d212074
  402b18:	5f545220 	.word	0x5f545220
  402b1c:	4c4c554e 	.word	0x4c4c554e
  402b20:	6f282100 	.word	0x6f282100
  402b24:	63656a62 	.word	0x63656a62
  402b28:	743e2d74 	.word	0x743e2d74
  402b2c:	20657079 	.word	0x20657079
  402b30:	54522026 	.word	0x54522026
  402b34:	6a624f5f 	.word	0x6a624f5f
  402b38:	5f746365 	.word	0x5f746365
  402b3c:	73616c43 	.word	0x73616c43
  402b40:	74535f73 	.word	0x74535f73
  402b44:	63697461 	.word	0x63697461
  402b48:	68740029 	.word	0x68740029
  402b4c:	64616572 	.word	0x64616572
  402b50:	203d2120 	.word	0x203d2120
  402b54:	4e5f5452 	.word	0x4e5f5452
  402b58:	004c4c55 	.word	0x004c4c55
  402b5c:	72687428 	.word	0x72687428
  402b60:	2d646165 	.word	0x2d646165
  402b64:	6174733e 	.word	0x6174733e
  402b68:	20262074 	.word	0x20262074
  402b6c:	545f5452 	.word	0x545f5452
  402b70:	41455248 	.word	0x41455248
  402b74:	54535f44 	.word	0x54535f44
  402b78:	4d5f5441 	.word	0x4d5f5441
  402b7c:	294b5341 	.word	0x294b5341
  402b80:	203d3d20 	.word	0x203d3d20
  402b84:	545f5452 	.word	0x545f5452
  402b88:	41455248 	.word	0x41455248
  402b8c:	55535f44 	.word	0x55535f44
  402b90:	4e455053 	.word	0x4e455053
  402b94:	74720044 	.word	0x74720044
  402b98:	6a626f5f 	.word	0x6a626f5f
  402b9c:	5f746365 	.word	0x5f746365
  402ba0:	5f746567 	.word	0x5f746567
  402ba4:	65707974 	.word	0x65707974
  402ba8:	74722828 	.word	0x74722828
  402bac:	6a626f5f 	.word	0x6a626f5f
  402bb0:	5f746365 	.word	0x5f746365
  402bb4:	68742974 	.word	0x68742974
  402bb8:	64616572 	.word	0x64616572
  402bbc:	3d3d2029 	.word	0x3d3d2029
  402bc0:	5f545220 	.word	0x5f545220
  402bc4:	656a624f 	.word	0x656a624f
  402bc8:	435f7463 	.word	0x435f7463
  402bcc:	7373616c 	.word	0x7373616c
  402bd0:	7268545f 	.word	0x7268545f
  402bd4:	00646165 	.word	0x00646165
  402bd8:	6f5f7472 	.word	0x6f5f7472
  402bdc:	63656a62 	.word	0x63656a62
  402be0:	73695f74 	.word	0x73695f74
  402be4:	7379735f 	.word	0x7379735f
  402be8:	6f6d6574 	.word	0x6f6d6574
  402bec:	63656a62 	.word	0x63656a62
  402bf0:	72282874 	.word	0x72282874
  402bf4:	626f5f74 	.word	0x626f5f74
  402bf8:	7463656a 	.word	0x7463656a
  402bfc:	7429745f 	.word	0x7429745f
  402c00:	61657268 	.word	0x61657268
  402c04:	3d202964 	.word	0x3d202964
  402c08:	5452203d 	.word	0x5452203d
  402c0c:	4c41465f 	.word	0x4c41465f
  402c10:	74004553 	.word	0x74004553
  402c14:	61657268 	.word	0x61657268
  402c18:	3d212064 	.word	0x3d212064
  402c1c:	64692620 	.word	0x64692620
  402c20:	2800656c 	.word	0x2800656c
  402c24:	65726874 	.word	0x65726874
  402c28:	3e2d6461 	.word	0x3e2d6461
  402c2c:	74617473 	.word	0x74617473
  402c30:	52202620 	.word	0x52202620
  402c34:	48545f54 	.word	0x48545f54
  402c38:	44414552 	.word	0x44414552
  402c3c:	4154535f 	.word	0x4154535f
  402c40:	414d5f54 	.word	0x414d5f54
  402c44:	20294b53 	.word	0x20294b53
  402c48:	52203d3d 	.word	0x52203d3d
  402c4c:	48545f54 	.word	0x48545f54
  402c50:	44414552 	.word	0x44414552
  402c54:	494e495f 	.word	0x494e495f
  402c58:	72700054 	.word	0x72700054
  402c5c:	69726f69 	.word	0x69726f69
  402c60:	3c207974 	.word	0x3c207974
  402c64:	5f545220 	.word	0x5f545220
  402c68:	45524854 	.word	0x45524854
  402c6c:	505f4441 	.word	0x505f4441
  402c70:	524f4952 	.word	0x524f4952
  402c74:	5f595449 	.word	0x5f595449
  402c78:	0058414d 	.word	0x0058414d
  402c7c:	63617473 	.word	0x63617473
  402c80:	74735f6b 	.word	0x74735f6b
  402c84:	20747261 	.word	0x20747261
  402c88:	52203d21 	.word	0x52203d21
  402c8c:	554e5f54 	.word	0x554e5f54
  402c90:	74004c4c 	.word	0x74004c4c
  402c94:	72656d69 	.word	0x72656d69
  402c98:	203d2120 	.word	0x203d2120
  402c9c:	4e5f5452 	.word	0x4e5f5452
  402ca0:	004c4c55 	.word	0x004c4c55
  402ca4:	6f5f7472 	.word	0x6f5f7472
  402ca8:	63656a62 	.word	0x63656a62
  402cac:	65675f74 	.word	0x65675f74
  402cb0:	79745f74 	.word	0x79745f74
  402cb4:	26286570 	.word	0x26286570
  402cb8:	656d6974 	.word	0x656d6974
  402cbc:	703e2d72 	.word	0x703e2d72
  402cc0:	6e657261 	.word	0x6e657261
  402cc4:	3d202974 	.word	0x3d202974
  402cc8:	5452203d 	.word	0x5452203d
  402ccc:	6a624f5f 	.word	0x6a624f5f
  402cd0:	5f746365 	.word	0x5f746365
  402cd4:	73616c43 	.word	0x73616c43
  402cd8:	69545f73 	.word	0x69545f73
  402cdc:	0072656d 	.word	0x0072656d
  402ce0:	6f5f7472 	.word	0x6f5f7472
  402ce4:	63656a62 	.word	0x63656a62
  402ce8:	73695f74 	.word	0x73695f74
  402cec:	7379735f 	.word	0x7379735f
  402cf0:	6f6d6574 	.word	0x6f6d6574
  402cf4:	63656a62 	.word	0x63656a62
  402cf8:	74262874 	.word	0x74262874
  402cfc:	72656d69 	.word	0x72656d69
  402d00:	61703e2d 	.word	0x61703e2d
  402d04:	746e6572 	.word	0x746e6572
  402d08:	69740029 	.word	0x69740029
  402d0c:	2d72656d 	.word	0x2d72656d
  402d10:	696e693e 	.word	0x696e693e
  402d14:	69745f74 	.word	0x69745f74
  402d18:	3c206b63 	.word	0x3c206b63
  402d1c:	5f545220 	.word	0x5f545220
  402d20:	4b434954 	.word	0x4b434954
  402d24:	58414d5f 	.word	0x58414d5f
  402d28:	32202f20 	.word	0x32202f20
  402d2c:	282a2800 	.word	0x282a2800
  402d30:	745f7472 	.word	0x745f7472
  402d34:	5f6b6369 	.word	0x5f6b6369
  402d38:	292a2074 	.word	0x292a2074
  402d3c:	29677261 	.word	0x29677261
  402d40:	52203c20 	.word	0x52203c20
  402d44:	49545f54 	.word	0x49545f54
  402d48:	4d5f4b43 	.word	0x4d5f4b43
  402d4c:	2f205841 	.word	0x2f205841
  402d50:	74003220 	.word	0x74003220
  402d54:	72656d69 	.word	0x72656d69
	...

00402d59 <__FUNCTION__.0>:
  402d59:	615f7673 695f7070 0074696e              sv_app_init.

00402d65 <__FUNCTION__.0>:
  402d65:	75706368 70636c32 6f6e5f75 69666974     hcpu2lcpu_notifi
  402d75:	69746163 635f6e6f 626c6c61 006b6361     cation_callback.

00402d85 <__FUNCTION__.1>:
  402d85:	5f474244 67697254 5f726567 48515249     DBG_Trigger_IRQH
  402d95:	6c646e61                                 andler.

00402d9c <__FUNCTION__.0>:
  402d9c:	615f7472 696c7070 69746163 695f6e6f     rt_application_i
  402dac:	0074696e                                nit.

00402db0 <__FUNCTION__.0>:
  402db0:	745f7472 61657268 64695f64 655f656c     rt_thread_idle_e
  402dc0:	74756378                                 xcute.

00402dc6 <__FUNCTION__.30>:
  402dc6:	735f7472 725f6d65 61656c65               rt_sem_release.

00402dd5 <__FUNCTION__.31>:
  402dd5:	735f7472 745f6d65 00656b61              rt_sem_take.

00402de1 <__FUNCTION__.35>:
  402de1:	735f7472 695f6d65 0074696e              rt_sem_init.

00402ded <__FUNCTION__.0>:
  402ded:	695f7472 7265746e 74707572 61656c5f     rt_interrupt_lea
  402dfd:	                                         ve.

00402e00 <__lowest_bit_bitmap>:
  402e00:	00010000 00010002 00010003 00010002     ................
  402e10:	00010004 00010002 00010003 00010002     ................
  402e20:	00010005 00010002 00010003 00010002     ................
  402e30:	00010004 00010002 00010003 00010002     ................
  402e40:	00010006 00010002 00010003 00010002     ................
  402e50:	00010004 00010002 00010003 00010002     ................
  402e60:	00010005 00010002 00010003 00010002     ................
  402e70:	00010004 00010002 00010003 00010002     ................
  402e80:	00010007 00010002 00010003 00010002     ................
  402e90:	00010004 00010002 00010003 00010002     ................
  402ea0:	00010005 00010002 00010003 00010002     ................
  402eb0:	00010004 00010002 00010003 00010002     ................
  402ec0:	00010006 00010002 00010003 00010002     ................
  402ed0:	00010004 00010002 00010003 00010002     ................
  402ee0:	00010005 00010002 00010003 00010002     ................
  402ef0:	00010004 00010002 00010003 00010002     ................

00402f00 <__FUNCTION__.4>:
  402f00:	665f7472 00656572                       rt_free.

00402f08 <__FUNCTION__.5>:
  402f08:	67756c70 6c6f685f                        plug_holes.

00402f13 <__FUNCTION__.7>:
  402f13:	6d5f7472 6f6c6c61                        rt_malloc.

00402f1d <__FUNCTION__.8>:
  402f1d:	74696e69 6165685f 6e655f70               init_heap_end.

00402f2b <__FUNCTION__.9>:
  402f2b:	735f7472 65747379 65685f6d 695f7061     rt_system_heap_i
  402f3b:	0074696e                                nit.

00402f3f <__FUNCTION__.1>:
  402f3f:	6f5f7472 63656a62 65675f74 79745f74     rt_object_get_ty
  402f4f:	                                         pe.

00402f52 <__FUNCTION__.2>:
  402f52:	6f5f7472 63656a62 73695f74 7379735f     rt_object_is_sys
  402f62:	6f6d6574 63656a62                        temobject.

00402f6c <__FUNCTION__.3>:
  402f6c:	6f5f7472 63656a62 65645f74 6574656c     rt_object_delete
	...

00402f7d <__FUNCTION__.4>:
  402f7d:	6f5f7472 63656a62 6c615f74 61636f6c     rt_object_alloca
  402f8d:	                                         te.

00402f90 <__FUNCTION__.5>:
  402f90:	6f5f7472 63656a62 65645f74 68636174     rt_object_detach
	...

00402fa1 <__FUNCTION__.6>:
  402fa1:	6f5f7472 63656a62 6e695f74               rt_object_init.

00402fb0 <__FUNCTION__.0>:
  402fb0:	735f7472 64656863 5f656c75 6f6d6572     rt_schedule_remo
  402fc0:	745f6576 61657268                        ve_thread.

00402fca <__FUNCTION__.1>:
  402fca:	735f7472 64656863 5f656c75 65736e69     rt_schedule_inse
  402fda:	745f7472 61657268                        rt_thread.

00402fe4 <__FUNCTION__.2>:
  402fe4:	5f74725f 65686373 656c7564 74735f72     _rt_scheduler_st
  402ff4:	5f6b6361 63656863                        ack_check.

00402ffe <__FUNCTION__.2>:
  402ffe:	745f7472 61657268 69745f64 756f656d     rt_thread_timeou
  40300e:	                                         t.

00403010 <__FUNCTION__.3>:
  403010:	745f7472 61657268 65725f64 656d7573     rt_thread_resume
	...

00403021 <__FUNCTION__.4>:
  403021:	745f7472 61657268 75735f64 6e657073     rt_thread_suspen
  403031:	                                         d.

00403033 <__FUNCTION__.5>:
  403033:	745f7472 61657268 6f635f64 6f72746e     rt_thread_contro
  403043:	                                         l.

00403045 <__FUNCTION__.6>:
  403045:	745f7472 61657268 6c735f64 00706565     rt_thread_sleep.

00403055 <__FUNCTION__.7>:
  403055:	745f7472 61657268 65645f64 6574656c     rt_thread_delete
	...

00403066 <__FUNCTION__.9>:
  403066:	745f7472 61657268 74735f64 75747261     rt_thread_startu
  403076:	                                         p.

00403078 <__FUNCTION__.10>:
  403078:	5f74725f 65726874 695f6461 0074696e     _rt_thread_init.

00403088 <__FUNCTION__.11>:
  403088:	745f7472 61657268 6e695f64               rt_thread_init.

00403097 <__FUNCTION__.0>:
  403097:	745f7472 72656d69 6e6f635f 6c6f7274     rt_timer_control
	...

004030a8 <__FUNCTION__.1>:
  4030a8:	745f7472 72656d69 6f74735f               rt_timer_stop.

004030b6 <__FUNCTION__.3>:
  4030b6:	745f7472 72656d69 6174735f               rt_timer_start.

004030c5 <__FUNCTION__.5>:
  4030c5:	745f7472 72656d69 7465645f 00686361     rt_timer_detach.

004030d5 <__FUNCTION__.6>:
  4030d5:	745f7472 72656d69 696e695f               rt_timer_init..

004030e4 <HAL_MspInit>:
  4030e4:	f7fd b8a2 	b.w	40022c <BSP_IO_Init>

004030e8 <HAL_SYSTICK_Config>:
  4030e8:	3801      	subs	r0, #1
  4030ea:	f1b0 7f80 	cmp.w	r0, #16777216	@ 0x1000000
  4030ee:	d20b      	bcs.n	403108 <HAL_SYSTICK_Config+0x20>
  4030f0:	f04f 23e0 	mov.w	r3, #3758153728	@ 0xe000e000
  4030f4:	21e0      	movs	r1, #224	@ 0xe0
  4030f6:	4a05      	ldr	r2, [pc, #20]	@ (40310c <HAL_SYSTICK_Config+0x24>)
  4030f8:	6158      	str	r0, [r3, #20]
  4030fa:	f882 1023 	strb.w	r1, [r2, #35]	@ 0x23
  4030fe:	2000      	movs	r0, #0
  403100:	2207      	movs	r2, #7
  403102:	6198      	str	r0, [r3, #24]
  403104:	611a      	str	r2, [r3, #16]
  403106:	4770      	bx	lr
  403108:	2001      	movs	r0, #1
  40310a:	4770      	bx	lr
  40310c:	e000ed00 	.word	0xe000ed00

00403110 <_init>:
  403110:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  403112:	bf00      	nop
  403114:	bcf8      	pop	{r3, r4, r5, r6, r7}
  403116:	bc08      	pop	{r3}
  403118:	469e      	mov	lr, r3
  40311a:	4770      	bx	lr

0040311c <_fini>:
  40311c:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
  40311e:	bf00      	nop
  403120:	bcf8      	pop	{r3, r4, r5, r6, r7}
  403122:	bc08      	pop	{r3}
  403124:	469e      	mov	lr, r3
  403126:	4770      	bx	lr

00403128 <__rt_init_rti_start>:
  403128:	08e3 0040                                   ..@.

0040312c <__rt_init_rti_board_start>:
  40312c:	08e7 0040                                   ..@.

00403130 <__rt_init_rti_board_end>:
  403130:	08eb 0040                                   ..@.

00403134 <__rt_init_libc_system_init>:
  403134:	26b9 0040                                   .&@.

00403138 <__rt_init_sys_init_debug_trigger>:
  403138:	0769 0040                                   i.@.

0040313c <__rt_init_rti_end>:
  40313c:	08ef 0040                                   ..@.

00403140 <__EH_FRAME_BEGIN__>:
  403140:	0000 0000                                   ....
