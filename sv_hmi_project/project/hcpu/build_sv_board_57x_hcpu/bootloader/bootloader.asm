
build_sv_board_57x_hcpu\bootloader\bootloader.elf:     file format elf32-littlearm


Disassembly of section .text:

20020204 <deregister_tm_clones>:
20020204:	4803      	ldr	r0, [pc, #12]	@ (20020214 <deregister_tm_clones+0x10>)
20020206:	4b04      	ldr	r3, [pc, #16]	@ (20020218 <deregister_tm_clones+0x14>)
20020208:	4283      	cmp	r3, r0
2002020a:	d002      	beq.n	20020212 <deregister_tm_clones+0xe>
2002020c:	4b03      	ldr	r3, [pc, #12]	@ (2002021c <deregister_tm_clones+0x18>)
2002020e:	b103      	cbz	r3, 20020212 <deregister_tm_clones+0xe>
20020210:	4718      	bx	r3
20020212:	4770      	bx	lr
20020214:	20044a08 	.word	0x20044a08
20020218:	20044a08 	.word	0x20044a08
2002021c:	00000000 	.word	0x00000000

20020220 <register_tm_clones>:
20020220:	4b06      	ldr	r3, [pc, #24]	@ (2002023c <register_tm_clones+0x1c>)
20020222:	4907      	ldr	r1, [pc, #28]	@ (20020240 <register_tm_clones+0x20>)
20020224:	1ac9      	subs	r1, r1, r3
20020226:	1089      	asrs	r1, r1, #2
20020228:	bf48      	it	mi
2002022a:	3101      	addmi	r1, #1
2002022c:	1049      	asrs	r1, r1, #1
2002022e:	d003      	beq.n	20020238 <register_tm_clones+0x18>
20020230:	4b04      	ldr	r3, [pc, #16]	@ (20020244 <register_tm_clones+0x24>)
20020232:	b10b      	cbz	r3, 20020238 <register_tm_clones+0x18>
20020234:	4801      	ldr	r0, [pc, #4]	@ (2002023c <register_tm_clones+0x1c>)
20020236:	4718      	bx	r3
20020238:	4770      	bx	lr
2002023a:	bf00      	nop
2002023c:	20044a08 	.word	0x20044a08
20020240:	20044a08 	.word	0x20044a08
20020244:	00000000 	.word	0x00000000

20020248 <__do_global_dtors_aux>:
20020248:	b510      	push	{r4, lr}
2002024a:	4c06      	ldr	r4, [pc, #24]	@ (20020264 <__do_global_dtors_aux+0x1c>)
2002024c:	7823      	ldrb	r3, [r4, #0]
2002024e:	b943      	cbnz	r3, 20020262 <__do_global_dtors_aux+0x1a>
20020250:	f7ff ffd8 	bl	20020204 <deregister_tm_clones>
20020254:	4b04      	ldr	r3, [pc, #16]	@ (20020268 <__do_global_dtors_aux+0x20>)
20020256:	b113      	cbz	r3, 2002025e <__do_global_dtors_aux+0x16>
20020258:	4804      	ldr	r0, [pc, #16]	@ (2002026c <__do_global_dtors_aux+0x24>)
2002025a:	f3af 8000 	nop.w
2002025e:	2301      	movs	r3, #1
20020260:	7023      	strb	r3, [r4, #0]
20020262:	bd10      	pop	{r4, pc}
20020264:	20044a08 	.word	0x20044a08
20020268:	00000000 	.word	0x00000000
2002026c:	20027c70 	.word	0x20027c70

20020270 <frame_dummy>:
20020270:	b508      	push	{r3, lr}
20020272:	4b05      	ldr	r3, [pc, #20]	@ (20020288 <frame_dummy+0x18>)
20020274:	b11b      	cbz	r3, 2002027e <frame_dummy+0xe>
20020276:	4905      	ldr	r1, [pc, #20]	@ (2002028c <frame_dummy+0x1c>)
20020278:	4805      	ldr	r0, [pc, #20]	@ (20020290 <frame_dummy+0x20>)
2002027a:	f3af 8000 	nop.w
2002027e:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
20020282:	f7ff bfcd 	b.w	20020220 <register_tm_clones>
20020286:	bf00      	nop
20020288:	00000000 	.word	0x00000000
2002028c:	20044a0c 	.word	0x20044a0c
20020290:	20027c70 	.word	0x20027c70

20020294 <boot_uart_tx>:
20020294:	2300      	movs	r3, #0
20020296:	b510      	push	{r4, lr}
20020298:	4293      	cmp	r3, r2
2002029a:	db00      	blt.n	2002029e <boot_uart_tx+0xa>
2002029c:	bd10      	pop	{r4, pc}
2002029e:	69c4      	ldr	r4, [r0, #28]
200202a0:	0624      	lsls	r4, r4, #24
200202a2:	d5fc      	bpl.n	2002029e <boot_uart_tx+0xa>
200202a4:	5ccc      	ldrb	r4, [r1, r3]
200202a6:	3301      	adds	r3, #1
200202a8:	6284      	str	r4, [r0, #40]	@ 0x28
200202aa:	e7f5      	b.n	20020298 <boot_uart_tx+0x4>

200202ac <mpu_config>:
200202ac:	4770      	bx	lr

200202ae <cache_enable>:
200202ae:	4770      	bx	lr

200202b0 <board_pinmux_mpi1_type1>:
200202b0:	b510      	push	{r4, lr}
200202b2:	2100      	movs	r1, #0
200202b4:	f640 3004 	movw	r0, #2820	@ 0xb04
200202b8:	f004 f92e 	bl	20024518 <HAL_PIN_Set2>
200202bc:	2100      	movs	r1, #0
200202be:	f44f 7082 	mov.w	r0, #260	@ 0x104
200202c2:	f004 f929 	bl	20024518 <HAL_PIN_Set2>
200202c6:	f44f 7180 	mov.w	r1, #256	@ 0x100
200202ca:	f640 5004 	movw	r0, #3332	@ 0xd04
200202ce:	f004 f923 	bl	20024518 <HAL_PIN_Set2>
200202d2:	f44f 7180 	mov.w	r1, #256	@ 0x100
200202d6:	f44f 7041 	mov.w	r0, #772	@ 0x304
200202da:	f004 f91d 	bl	20024518 <HAL_PIN_Set2>
200202de:	f44f 7140 	mov.w	r1, #768	@ 0x300
200202e2:	f240 5004 	movw	r0, #1284	@ 0x504
200202e6:	f004 f917 	bl	20024518 <HAL_PIN_Set2>
200202ea:	f44f 7140 	mov.w	r1, #768	@ 0x300
200202ee:	f640 4004 	movw	r0, #3076	@ 0xc04
200202f2:	f004 f911 	bl	20024518 <HAL_PIN_Set2>
200202f6:	2400      	movs	r4, #0
200202f8:	2201      	movs	r2, #1
200202fa:	3401      	adds	r4, #1
200202fc:	4611      	mov	r1, r2
200202fe:	4620      	mov	r0, r4
20020300:	f004 f954 	bl	200245ac <HAL_PIN_Set_DS0>
20020304:	2200      	movs	r2, #0
20020306:	2101      	movs	r1, #1
20020308:	4620      	mov	r0, r4
2002030a:	f004 f965 	bl	200245d8 <HAL_PIN_Set_DS1>
2002030e:	2c0d      	cmp	r4, #13
20020310:	d1f2      	bne.n	200202f8 <board_pinmux_mpi1_type1+0x48>
20020312:	bd10      	pop	{r4, pc}

20020314 <board_pinmux_mpi1_type2>:
20020314:	b510      	push	{r4, lr}
20020316:	2100      	movs	r1, #0
20020318:	f640 3004 	movw	r0, #2820	@ 0xb04
2002031c:	f004 f8fc 	bl	20024518 <HAL_PIN_Set2>
20020320:	2100      	movs	r1, #0
20020322:	f240 4004 	movw	r0, #1028	@ 0x404
20020326:	f004 f8f7 	bl	20024518 <HAL_PIN_Set2>
2002032a:	f44f 7180 	mov.w	r1, #256	@ 0x100
2002032e:	f640 5004 	movw	r0, #3332	@ 0xd04
20020332:	f004 f8f1 	bl	20024518 <HAL_PIN_Set2>
20020336:	f44f 7180 	mov.w	r1, #256	@ 0x100
2002033a:	f44f 7041 	mov.w	r0, #772	@ 0x304
2002033e:	f004 f8eb 	bl	20024518 <HAL_PIN_Set2>
20020342:	f44f 7140 	mov.w	r1, #768	@ 0x300
20020346:	f44f 7001 	mov.w	r0, #516	@ 0x204
2002034a:	f004 f8e5 	bl	20024518 <HAL_PIN_Set2>
2002034e:	f44f 7140 	mov.w	r1, #768	@ 0x300
20020352:	f640 2004 	movw	r0, #2564	@ 0xa04
20020356:	f004 f8df 	bl	20024518 <HAL_PIN_Set2>
2002035a:	2400      	movs	r4, #0
2002035c:	2201      	movs	r2, #1
2002035e:	3401      	adds	r4, #1
20020360:	4611      	mov	r1, r2
20020362:	4620      	mov	r0, r4
20020364:	f004 f922 	bl	200245ac <HAL_PIN_Set_DS0>
20020368:	2200      	movs	r2, #0
2002036a:	2101      	movs	r1, #1
2002036c:	4620      	mov	r0, r4
2002036e:	f004 f933 	bl	200245d8 <HAL_PIN_Set_DS1>
20020372:	2c0d      	cmp	r4, #13
20020374:	d1f2      	bne.n	2002035c <board_pinmux_mpi1_type2+0x48>
20020376:	bd10      	pop	{r4, pc}

20020378 <board_pinmux_mpi2>:
20020378:	b510      	push	{r4, lr}
2002037a:	2100      	movs	r1, #0
2002037c:	f641 2004 	movw	r0, #6660	@ 0x1a04
20020380:	f004 f8ca 	bl	20024518 <HAL_PIN_Set2>
20020384:	2100      	movs	r1, #0
20020386:	f241 4004 	movw	r0, #5124	@ 0x1404
2002038a:	f004 f8c5 	bl	20024518 <HAL_PIN_Set2>
2002038e:	f44f 7180 	mov.w	r1, #256	@ 0x100
20020392:	f641 0004 	movw	r0, #6148	@ 0x1804
20020396:	f004 f8bf 	bl	20024518 <HAL_PIN_Set2>
2002039a:	f44f 7180 	mov.w	r1, #256	@ 0x100
2002039e:	f241 3004 	movw	r0, #4868	@ 0x1304
200203a2:	f004 f8b9 	bl	20024518 <HAL_PIN_Set2>
200203a6:	f44f 7140 	mov.w	r1, #768	@ 0x300
200203aa:	f241 2004 	movw	r0, #4612	@ 0x1204
200203ae:	f004 f8b3 	bl	20024518 <HAL_PIN_Set2>
200203b2:	f44f 7140 	mov.w	r1, #768	@ 0x300
200203b6:	f641 1004 	movw	r0, #6404	@ 0x1904
200203ba:	f004 f8ad 	bl	20024518 <HAL_PIN_Set2>
200203be:	240e      	movs	r4, #14
200203c0:	2201      	movs	r2, #1
200203c2:	4620      	mov	r0, r4
200203c4:	4611      	mov	r1, r2
200203c6:	f004 f8f1 	bl	200245ac <HAL_PIN_Set_DS0>
200203ca:	4620      	mov	r0, r4
200203cc:	2200      	movs	r2, #0
200203ce:	2101      	movs	r1, #1
200203d0:	3401      	adds	r4, #1
200203d2:	f004 f901 	bl	200245d8 <HAL_PIN_Set_DS1>
200203d6:	2c1b      	cmp	r4, #27
200203d8:	d1f2      	bne.n	200203c0 <board_pinmux_mpi2+0x48>
200203da:	bd10      	pop	{r4, pc}

200203dc <board_pinmux_mpi3>:
200203dc:	b510      	push	{r4, lr}
200203de:	2100      	movs	r1, #0
200203e0:	f642 3001 	movw	r0, #11009	@ 0x2b01
200203e4:	f004 f898 	bl	20024518 <HAL_PIN_Set2>
200203e8:	2100      	movs	r1, #0
200203ea:	f242 7001 	movw	r0, #9985	@ 0x2701
200203ee:	f004 f893 	bl	20024518 <HAL_PIN_Set2>
200203f2:	f44f 7180 	mov.w	r1, #256	@ 0x100
200203f6:	f642 2001 	movw	r0, #10753	@ 0x2a01
200203fa:	f004 f88d 	bl	20024518 <HAL_PIN_Set2>
200203fe:	f44f 7180 	mov.w	r1, #256	@ 0x100
20020402:	f642 0001 	movw	r0, #10241	@ 0x2801
20020406:	f004 f887 	bl	20024518 <HAL_PIN_Set2>
2002040a:	f44f 7140 	mov.w	r1, #768	@ 0x300
2002040e:	f642 1001 	movw	r0, #10497	@ 0x2901
20020412:	f004 f881 	bl	20024518 <HAL_PIN_Set2>
20020416:	f44f 7140 	mov.w	r1, #768	@ 0x300
2002041a:	f642 4001 	movw	r0, #11265	@ 0x2c01
2002041e:	f004 f87b 	bl	20024518 <HAL_PIN_Set2>
20020422:	f44f 3280 	mov.w	r2, #65536	@ 0x10000
20020426:	4b13      	ldr	r3, [pc, #76]	@ (20020474 <board_pinmux_mpi3+0x98>)
20020428:	2427      	movs	r4, #39	@ 0x27
2002042a:	f8c3 20ac 	str.w	r2, [r3, #172]	@ 0xac
2002042e:	f44f 5280 	mov.w	r2, #4096	@ 0x1000
20020432:	f8c3 20ac 	str.w	r2, [r3, #172]	@ 0xac
20020436:	f44f 4200 	mov.w	r2, #32768	@ 0x8000
2002043a:	f8c3 20ac 	str.w	r2, [r3, #172]	@ 0xac
2002043e:	f44f 5200 	mov.w	r2, #8192	@ 0x2000
20020442:	f8c3 20ac 	str.w	r2, [r3, #172]	@ 0xac
20020446:	f44f 4280 	mov.w	r2, #16384	@ 0x4000
2002044a:	f8c3 20ac 	str.w	r2, [r3, #172]	@ 0xac
2002044e:	f44f 3200 	mov.w	r2, #131072	@ 0x20000
20020452:	f8c3 20ac 	str.w	r2, [r3, #172]	@ 0xac
20020456:	2201      	movs	r2, #1
20020458:	4620      	mov	r0, r4
2002045a:	4611      	mov	r1, r2
2002045c:	f004 f8a6 	bl	200245ac <HAL_PIN_Set_DS0>
20020460:	4620      	mov	r0, r4
20020462:	2200      	movs	r2, #0
20020464:	2101      	movs	r1, #1
20020466:	3401      	adds	r4, #1
20020468:	f004 f8b6 	bl	200245d8 <HAL_PIN_Set_DS1>
2002046c:	2c2d      	cmp	r4, #45	@ 0x2d
2002046e:	d1f2      	bne.n	20020456 <board_pinmux_mpi3+0x7a>
20020470:	bd10      	pop	{r4, pc}
20020472:	bf00      	nop
20020474:	500ca000 	.word	0x500ca000

20020478 <board_pinmux_sd>:
20020478:	b510      	push	{r4, lr}
2002047a:	f44f 7140 	mov.w	r1, #768	@ 0x300
2002047e:	f642 2002 	movw	r0, #10754	@ 0x2a02
20020482:	f004 f849 	bl	20024518 <HAL_PIN_Set2>
20020486:	f44f 4300 	mov.w	r3, #32768	@ 0x8000
2002048a:	4c1c      	ldr	r4, [pc, #112]	@ (200204fc <board_pinmux_sd+0x84>)
2002048c:	2014      	movs	r0, #20
2002048e:	f8c4 30ac 	str.w	r3, [r4, #172]	@ 0xac
20020492:	f001 fafa 	bl	20021a8a <HAL_Delay_us>
20020496:	2100      	movs	r1, #0
20020498:	f642 1002 	movw	r0, #10498	@ 0x2902
2002049c:	f004 f83c 	bl	20024518 <HAL_PIN_Set2>
200204a0:	f44f 7140 	mov.w	r1, #768	@ 0x300
200204a4:	f642 3002 	movw	r0, #11010	@ 0x2b02
200204a8:	f004 f836 	bl	20024518 <HAL_PIN_Set2>
200204ac:	f44f 7140 	mov.w	r1, #768	@ 0x300
200204b0:	f642 4002 	movw	r0, #11266	@ 0x2c02
200204b4:	f004 f830 	bl	20024518 <HAL_PIN_Set2>
200204b8:	f44f 7140 	mov.w	r1, #768	@ 0x300
200204bc:	f242 7002 	movw	r0, #9986	@ 0x2702
200204c0:	f004 f82a 	bl	20024518 <HAL_PIN_Set2>
200204c4:	f44f 7140 	mov.w	r1, #768	@ 0x300
200204c8:	f642 0002 	movw	r0, #10242	@ 0x2802
200204cc:	f004 f824 	bl	20024518 <HAL_PIN_Set2>
200204d0:	f44f 4380 	mov.w	r3, #16384	@ 0x4000
200204d4:	f8c4 30ac 	str.w	r3, [r4, #172]	@ 0xac
200204d8:	f44f 3380 	mov.w	r3, #65536	@ 0x10000
200204dc:	f8c4 30ac 	str.w	r3, [r4, #172]	@ 0xac
200204e0:	f44f 3300 	mov.w	r3, #131072	@ 0x20000
200204e4:	f8c4 30ac 	str.w	r3, [r4, #172]	@ 0xac
200204e8:	f44f 5380 	mov.w	r3, #4096	@ 0x1000
200204ec:	f8c4 30ac 	str.w	r3, [r4, #172]	@ 0xac
200204f0:	f44f 5300 	mov.w	r3, #8192	@ 0x2000
200204f4:	f8c4 30ac 	str.w	r3, [r4, #172]	@ 0xac
200204f8:	bd10      	pop	{r4, pc}
200204fa:	bf00      	nop
200204fc:	500ca000 	.word	0x500ca000

20020500 <board_boot_from>:
20020500:	b508      	push	{r3, lr}
20020502:	2000      	movs	r0, #0
20020504:	f007 fea2 	bl	2002824c <HAL_Get_backup>
20020508:	f000 000f 	and.w	r0, r0, #15
2002050c:	bd08      	pop	{r3, pc}

2002050e <board_init>:
2002050e:	f004 bbb7 	b.w	20024c80 <BSP_System_Config>

20020512 <bootloader_switch_clock>:
20020512:	b508      	push	{r3, lr}
20020514:	2102      	movs	r1, #2
20020516:	2004      	movs	r0, #4
20020518:	f004 f9c8 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
2002051c:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
20020520:	2102      	movs	r1, #2
20020522:	2006      	movs	r0, #6
20020524:	f004 b9c2 	b.w	200248ac <HAL_RCC_HCPU_ClockSelect>

20020528 <board_init_psram>:
20020528:	2201      	movs	r2, #1
2002052a:	b508      	push	{r3, lr}
2002052c:	4611      	mov	r1, r2
2002052e:	2000      	movs	r0, #0
20020530:	f007 feb2 	bl	20028298 <HAL_PMU_ConfigPeriLdo>
20020534:	2001      	movs	r0, #1
20020536:	f7ff ffec 	bl	20020512 <bootloader_switch_clock>
2002053a:	2002      	movs	r0, #2
2002053c:	f001 f956 	bl	200217ec <BSP_SetFlash1DIV>
20020540:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
20020544:	f001 b8ec 	b.w	20021720 <bsp_psramc_init>

20020548 <erase_nor>:
20020548:	b570      	push	{r4, r5, r6, lr}
2002054a:	4b13      	ldr	r3, [pc, #76]	@ (20020598 <erase_nor+0x50>)
2002054c:	460c      	mov	r4, r1
2002054e:	681e      	ldr	r6, [r3, #0]
20020550:	6933      	ldr	r3, [r6, #16]
20020552:	4283      	cmp	r3, r0
20020554:	d901      	bls.n	2002055a <erase_nor+0x12>
20020556:	2001      	movs	r0, #1
20020558:	bd70      	pop	{r4, r5, r6, pc}
2002055a:	6972      	ldr	r2, [r6, #20]
2002055c:	441a      	add	r2, r3
2002055e:	4282      	cmp	r2, r0
20020560:	d3f9      	bcc.n	20020556 <erase_nor+0xe>
20020562:	1ac0      	subs	r0, r0, r3
20020564:	f3c0 030b 	ubfx	r3, r0, #0, #12
20020568:	b97b      	cbnz	r3, 2002058a <erase_nor+0x42>
2002056a:	f3c1 030b 	ubfx	r3, r1, #0, #12
2002056e:	b97b      	cbnz	r3, 20020590 <erase_nor+0x48>
20020570:	1845      	adds	r5, r0, r1
20020572:	1b29      	subs	r1, r5, r4
20020574:	b90c      	cbnz	r4, 2002057a <erase_nor+0x32>
20020576:	4620      	mov	r0, r4
20020578:	e7ee      	b.n	20020558 <erase_nor+0x10>
2002057a:	4630      	mov	r0, r6
2002057c:	f003 f937 	bl	200237ee <HAL_QSPIEX_SECT_ERASE>
20020580:	2800      	cmp	r0, #0
20020582:	d1e8      	bne.n	20020556 <erase_nor+0xe>
20020584:	f5a4 5480 	sub.w	r4, r4, #4096	@ 0x1000
20020588:	e7f3      	b.n	20020572 <erase_nor+0x2a>
2002058a:	f04f 30ff 	mov.w	r0, #4294967295
2002058e:	e7e3      	b.n	20020558 <erase_nor+0x10>
20020590:	f06f 0001 	mvn.w	r0, #1
20020594:	e7e0      	b.n	20020558 <erase_nor+0x10>
20020596:	bf00      	nop
20020598:	20046d30 	.word	0x20046d30

2002059c <write_nor>:
2002059c:	e92d 43f8 	stmdb	sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
200205a0:	4b1e      	ldr	r3, [pc, #120]	@ (2002061c <write_nor+0x80>)
200205a2:	460f      	mov	r7, r1
200205a4:	f8d3 8000 	ldr.w	r8, [r3]
200205a8:	4616      	mov	r6, r2
200205aa:	f8d8 5010 	ldr.w	r5, [r8, #16]
200205ae:	4285      	cmp	r5, r0
200205b0:	d902      	bls.n	200205b8 <write_nor+0x1c>
200205b2:	2000      	movs	r0, #0
200205b4:	e8bd 83f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
200205b8:	f8d8 2014 	ldr.w	r2, [r8, #20]
200205bc:	442a      	add	r2, r5
200205be:	4282      	cmp	r2, r0
200205c0:	d3f7      	bcc.n	200205b2 <write_nor+0x16>
200205c2:	1b45      	subs	r5, r0, r5
200205c4:	f015 04ff 	ands.w	r4, r5, #255	@ 0xff
200205c8:	d012      	beq.n	200205f0 <write_nor+0x54>
200205ca:	f5c4 7480 	rsb	r4, r4, #256	@ 0x100
200205ce:	42b4      	cmp	r4, r6
200205d0:	bf28      	it	cs
200205d2:	4634      	movcs	r4, r6
200205d4:	460a      	mov	r2, r1
200205d6:	4623      	mov	r3, r4
200205d8:	4629      	mov	r1, r5
200205da:	4640      	mov	r0, r8
200205dc:	f003 f822 	bl	20023624 <HAL_QSPIEX_WRITE_PAGE>
200205e0:	4284      	cmp	r4, r0
200205e2:	d1e6      	bne.n	200205b2 <write_nor+0x16>
200205e4:	4425      	add	r5, r4
200205e6:	4427      	add	r7, r4
200205e8:	1b34      	subs	r4, r6, r4
200205ea:	b91c      	cbnz	r4, 200205f4 <write_nor+0x58>
200205ec:	4630      	mov	r0, r6
200205ee:	e7e1      	b.n	200205b4 <write_nor+0x18>
200205f0:	4634      	mov	r4, r6
200205f2:	e7fa      	b.n	200205ea <write_nor+0x4e>
200205f4:	f5b4 7f80 	cmp.w	r4, #256	@ 0x100
200205f8:	46a1      	mov	r9, r4
200205fa:	bf28      	it	cs
200205fc:	f44f 7980 	movcs.w	r9, #256	@ 0x100
20020600:	463a      	mov	r2, r7
20020602:	464b      	mov	r3, r9
20020604:	4629      	mov	r1, r5
20020606:	4640      	mov	r0, r8
20020608:	f003 f80c 	bl	20023624 <HAL_QSPIEX_WRITE_PAGE>
2002060c:	4581      	cmp	r9, r0
2002060e:	d1d0      	bne.n	200205b2 <write_nor+0x16>
20020610:	444d      	add	r5, r9
20020612:	444f      	add	r7, r9
20020614:	eba4 0409 	sub.w	r4, r4, r9
20020618:	e7e7      	b.n	200205ea <write_nor+0x4e>
2002061a:	bf00      	nop
2002061c:	20046d30 	.word	0x20046d30

20020620 <read_nor>:
20020620:	460b      	mov	r3, r1
20020622:	b510      	push	{r4, lr}
20020624:	4614      	mov	r4, r2
20020626:	4601      	mov	r1, r0
20020628:	4618      	mov	r0, r3
2002062a:	f005 ff02 	bl	20026432 <memcpy>
2002062e:	4620      	mov	r0, r4
20020630:	bd10      	pop	{r4, pc}
	...

20020634 <read_nand>:
20020634:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20020638:	2600      	movs	r6, #0
2002063a:	460f      	mov	r7, r1
2002063c:	4615      	mov	r5, r2
2002063e:	46b0      	mov	r8, r6
20020640:	4b19      	ldr	r3, [pc, #100]	@ (200206a8 <read_nand+0x74>)
20020642:	f8df a068 	ldr.w	sl, [pc, #104]	@ 200206ac <read_nand+0x78>
20020646:	681b      	ldr	r3, [r3, #0]
20020648:	f8df b064 	ldr.w	fp, [pc, #100]	@ 200206b0 <read_nand+0x7c>
2002064c:	691b      	ldr	r3, [r3, #16]
2002064e:	4604      	mov	r4, r0
20020650:	4283      	cmp	r3, r0
20020652:	b085      	sub	sp, #20
20020654:	bf98      	it	ls
20020656:	1ac4      	subls	r4, r0, r3
20020658:	b91d      	cbnz	r5, 20020662 <read_nand+0x2e>
2002065a:	4630      	mov	r0, r6
2002065c:	b005      	add	sp, #20
2002065e:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
20020662:	f8da 1000 	ldr.w	r1, [sl]
20020666:	f8db 0000 	ldr.w	r0, [fp]
2002066a:	42a9      	cmp	r1, r5
2002066c:	fbb0 fcf1 	udiv	ip, r0, r1
20020670:	4689      	mov	r9, r1
20020672:	f101 32ff 	add.w	r2, r1, #4294967295
20020676:	bf28      	it	cs
20020678:	46a9      	movcs	r9, r5
2002067a:	fbb4 f1f1 	udiv	r1, r4, r1
2002067e:	f10c 3cff 	add.w	ip, ip, #4294967295
20020682:	fbb4 f0f0 	udiv	r0, r4, r0
20020686:	e9cd 8801 	strd	r8, r8, [sp, #4]
2002068a:	f8cd 9000 	str.w	r9, [sp]
2002068e:	19bb      	adds	r3, r7, r6
20020690:	4022      	ands	r2, r4
20020692:	ea0c 0101 	and.w	r1, ip, r1
20020696:	f004 fedb 	bl	20025450 <bbm_read_page>
2002069a:	4548      	cmp	r0, r9
2002069c:	d1dd      	bne.n	2002065a <read_nand+0x26>
2002069e:	4406      	add	r6, r0
200206a0:	1a2d      	subs	r5, r5, r0
200206a2:	4404      	add	r4, r0
200206a4:	e7d8      	b.n	20020658 <read_nand+0x24>
200206a6:	bf00      	nop
200206a8:	20046d30 	.word	0x20046d30
200206ac:	20042c04 	.word	0x20042c04
200206b0:	20042c00 	.word	0x20042c00

200206b4 <read_sdnand>:
200206b4:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
200206b8:	f3c0 0408 	ubfx	r4, r0, #0, #9
200206bc:	460e      	mov	r6, r1
200206be:	4615      	mov	r5, r2
200206c0:	f100 481c 	add.w	r8, r0, #2617245696	@ 0x9c000000
200206c4:	b38c      	cbz	r4, 2002072a <read_sdnand+0x76>
200206c6:	f8df 9078 	ldr.w	r9, [pc, #120]	@ 20020740 <read_sdnand+0x8c>
200206ca:	f5c4 7700 	rsb	r7, r4, #512	@ 0x200
200206ce:	eba8 0004 	sub.w	r0, r8, r4
200206d2:	f44f 7200 	mov.w	r2, #512	@ 0x200
200206d6:	4649      	mov	r1, r9
200206d8:	f000 fefa 	bl	200214d0 <sd_read_data>
200206dc:	42af      	cmp	r7, r5
200206de:	bf28      	it	cs
200206e0:	462f      	movcs	r7, r5
200206e2:	4630      	mov	r0, r6
200206e4:	eb09 0104 	add.w	r1, r9, r4
200206e8:	463a      	mov	r2, r7
200206ea:	f005 fea2 	bl	20026432 <memcpy>
200206ee:	1bec      	subs	r4, r5, r7
200206f0:	44b8      	add	r8, r7
200206f2:	443e      	add	r6, r7
200206f4:	2700      	movs	r7, #0
200206f6:	f424 7aff 	bic.w	sl, r4, #510	@ 0x1fe
200206fa:	f02a 0a01 	bic.w	sl, sl, #1
200206fe:	4557      	cmp	r7, sl
20020700:	eb07 0906 	add.w	r9, r7, r6
20020704:	eb08 0007 	add.w	r0, r8, r7
20020708:	d111      	bne.n	2002072e <read_sdnand+0x7a>
2002070a:	f3c4 0408 	ubfx	r4, r4, #0, #9
2002070e:	b14c      	cbz	r4, 20020724 <read_sdnand+0x70>
20020710:	f44f 7200 	mov.w	r2, #512	@ 0x200
20020714:	490a      	ldr	r1, [pc, #40]	@ (20020740 <read_sdnand+0x8c>)
20020716:	f000 fedb 	bl	200214d0 <sd_read_data>
2002071a:	4622      	mov	r2, r4
2002071c:	4648      	mov	r0, r9
2002071e:	4908      	ldr	r1, [pc, #32]	@ (20020740 <read_sdnand+0x8c>)
20020720:	f005 fe87 	bl	20026432 <memcpy>
20020724:	4628      	mov	r0, r5
20020726:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
2002072a:	4614      	mov	r4, r2
2002072c:	e7e2      	b.n	200206f4 <read_sdnand+0x40>
2002072e:	f44f 7200 	mov.w	r2, #512	@ 0x200
20020732:	4649      	mov	r1, r9
20020734:	f000 fecc 	bl	200214d0 <sd_read_data>
20020738:	f507 7700 	add.w	r7, r7, #512	@ 0x200
2002073c:	e7df      	b.n	200206fe <read_sdnand+0x4a>
2002073e:	bf00      	nop
20020740:	20046b2c 	.word	0x20046b2c

20020744 <read_sdemmc>:
20020744:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
20020748:	f3c0 0408 	ubfx	r4, r0, #0, #9
2002074c:	460e      	mov	r6, r1
2002074e:	4615      	mov	r5, r2
20020750:	f100 481c 	add.w	r8, r0, #2617245696	@ 0x9c000000
20020754:	b38c      	cbz	r4, 200207ba <read_sdemmc+0x76>
20020756:	f8df 9078 	ldr.w	r9, [pc, #120]	@ 200207d0 <read_sdemmc+0x8c>
2002075a:	f5c4 7700 	rsb	r7, r4, #512	@ 0x200
2002075e:	eba8 0004 	sub.w	r0, r8, r4
20020762:	f44f 7200 	mov.w	r2, #512	@ 0x200
20020766:	4649      	mov	r1, r9
20020768:	f000 fd56 	bl	20021218 <emmc_read_data>
2002076c:	42af      	cmp	r7, r5
2002076e:	bf28      	it	cs
20020770:	462f      	movcs	r7, r5
20020772:	4630      	mov	r0, r6
20020774:	eb09 0104 	add.w	r1, r9, r4
20020778:	463a      	mov	r2, r7
2002077a:	f005 fe5a 	bl	20026432 <memcpy>
2002077e:	1bec      	subs	r4, r5, r7
20020780:	44b8      	add	r8, r7
20020782:	443e      	add	r6, r7
20020784:	2700      	movs	r7, #0
20020786:	f424 7aff 	bic.w	sl, r4, #510	@ 0x1fe
2002078a:	f02a 0a01 	bic.w	sl, sl, #1
2002078e:	4557      	cmp	r7, sl
20020790:	eb07 0906 	add.w	r9, r7, r6
20020794:	eb08 0007 	add.w	r0, r8, r7
20020798:	d111      	bne.n	200207be <read_sdemmc+0x7a>
2002079a:	f3c4 0408 	ubfx	r4, r4, #0, #9
2002079e:	b14c      	cbz	r4, 200207b4 <read_sdemmc+0x70>
200207a0:	f44f 7200 	mov.w	r2, #512	@ 0x200
200207a4:	490a      	ldr	r1, [pc, #40]	@ (200207d0 <read_sdemmc+0x8c>)
200207a6:	f000 fd37 	bl	20021218 <emmc_read_data>
200207aa:	4622      	mov	r2, r4
200207ac:	4648      	mov	r0, r9
200207ae:	4908      	ldr	r1, [pc, #32]	@ (200207d0 <read_sdemmc+0x8c>)
200207b0:	f005 fe3f 	bl	20026432 <memcpy>
200207b4:	4628      	mov	r0, r5
200207b6:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
200207ba:	4614      	mov	r4, r2
200207bc:	e7e2      	b.n	20020784 <read_sdemmc+0x40>
200207be:	f44f 7200 	mov.w	r2, #512	@ 0x200
200207c2:	4649      	mov	r1, r9
200207c4:	f000 fd28 	bl	20021218 <emmc_read_data>
200207c8:	f507 7700 	add.w	r7, r7, #512	@ 0x200
200207cc:	e7df      	b.n	2002078e <read_sdemmc+0x4a>
200207ce:	bf00      	nop
200207d0:	20046b2c 	.word	0x20046b2c

200207d4 <port_read_page>:
200207d4:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
200207d8:	4615      	mov	r5, r2
200207da:	460e      	mov	r6, r1
200207dc:	492b      	ldr	r1, [pc, #172]	@ (2002088c <port_read_page+0xb8>)
200207de:	461a      	mov	r2, r3
200207e0:	e9dd 3c08 	ldrd	r3, ip, [sp, #32]
200207e4:	680f      	ldr	r7, [r1, #0]
200207e6:	18e9      	adds	r1, r5, r3
200207e8:	428f      	cmp	r7, r1
200207ea:	f8dd e028 	ldr.w	lr, [sp, #40]	@ 0x28
200207ee:	d200      	bcs.n	200207f2 <port_read_page+0x1e>
200207f0:	e7fe      	b.n	200207f0 <port_read_page+0x1c>
200207f2:	4927      	ldr	r1, [pc, #156]	@ (20020890 <port_read_page+0xbc>)
200207f4:	f107 0980 	add.w	r9, r7, #128	@ 0x80
200207f8:	f1b9 0f00 	cmp.w	r9, #0
200207fc:	6809      	ldr	r1, [r1, #0]
200207fe:	dd18      	ble.n	20020832 <port_read_page+0x5e>
20020800:	4c24      	ldr	r4, [pc, #144]	@ (20020894 <port_read_page+0xc0>)
20020802:	f8d4 40b8 	ldr.w	r4, [r4, #184]	@ 0xb8
20020806:	f004 081f 	and.w	r8, r4, #31
2002080a:	44c8      	add	r8, r9
2002080c:	f024 041f 	bic.w	r4, r4, #31
20020810:	f3bf 8f4f 	dsb	sy
20020814:	f8df a084 	ldr.w	sl, [pc, #132]	@ 2002089c <port_read_page+0xc8>
20020818:	44a0      	add	r8, r4
2002081a:	f8ca 425c 	str.w	r4, [sl, #604]	@ 0x25c
2002081e:	3420      	adds	r4, #32
20020820:	eba8 0904 	sub.w	r9, r8, r4
20020824:	f1b9 0f00 	cmp.w	r9, #0
20020828:	dcf7      	bgt.n	2002081a <port_read_page+0x46>
2002082a:	f3bf 8f4f 	dsb	sy
2002082e:	f3bf 8f6f 	isb	sy
20020832:	07c4      	lsls	r4, r0, #31
20020834:	d51e      	bpl.n	20020874 <port_read_page+0xa0>
20020836:	4c17      	ldr	r4, [pc, #92]	@ (20020894 <port_read_page+0xc0>)
20020838:	f894 80d7 	ldrb.w	r8, [r4, #215]	@ 0xd7
2002083c:	f1b8 0f00 	cmp.w	r8, #0
20020840:	d018      	beq.n	20020874 <port_read_page+0xa0>
20020842:	f8d4 40b8 	ldr.w	r4, [r4, #184]	@ 0xb8
20020846:	f504 5880 	add.w	r8, r4, #4096	@ 0x1000
2002084a:	f004 041f 	and.w	r4, r4, #31
2002084e:	f504 6408 	add.w	r4, r4, #2176	@ 0x880
20020852:	f028 081f 	bic.w	r8, r8, #31
20020856:	f3bf 8f4f 	dsb	sy
2002085a:	f8df 9040 	ldr.w	r9, [pc, #64]	@ 2002089c <port_read_page+0xc8>
2002085e:	3c20      	subs	r4, #32
20020860:	2c00      	cmp	r4, #0
20020862:	f8c9 825c 	str.w	r8, [r9, #604]	@ 0x25c
20020866:	f108 0820 	add.w	r8, r8, #32
2002086a:	dcf8      	bgt.n	2002085e <port_read_page+0x8a>
2002086c:	f3bf 8f4f 	dsb	sy
20020870:	f3bf 8f6f 	isb	sy
20020874:	fb07 5506 	mla	r5, r7, r6, r5
20020878:	e9cd ce08 	strd	ip, lr, [sp, #32]
2002087c:	fb01 5100 	mla	r1, r1, r0, r5
20020880:	e8bd 47f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
20020884:	4804      	ldr	r0, [pc, #16]	@ (20020898 <port_read_page+0xc4>)
20020886:	f002 bdeb 	b.w	20023460 <HAL_NAND_READ_WITHOOB>
2002088a:	bf00      	nop
2002088c:	20042c04 	.word	0x20042c04
20020890:	20042c00 	.word	0x20042c00
20020894:	20046f70 	.word	0x20046f70
20020898:	20047018 	.word	0x20047018
2002089c:	e000ed00 	.word	0xe000ed00

200208a0 <bbm_get_bb>:
200208a0:	b410      	push	{r4}
200208a2:	4b1e      	ldr	r3, [pc, #120]	@ (2002091c <bbm_get_bb+0x7c>)
200208a4:	4601      	mov	r1, r0
200208a6:	6818      	ldr	r0, [r3, #0]
200208a8:	3080      	adds	r0, #128	@ 0x80
200208aa:	2800      	cmp	r0, #0
200208ac:	dd14      	ble.n	200208d8 <bbm_get_bb+0x38>
200208ae:	4b1c      	ldr	r3, [pc, #112]	@ (20020920 <bbm_get_bb+0x80>)
200208b0:	6e5b      	ldr	r3, [r3, #100]	@ 0x64
200208b2:	f003 021f 	and.w	r2, r3, #31
200208b6:	4402      	add	r2, r0
200208b8:	f023 031f 	bic.w	r3, r3, #31
200208bc:	f3bf 8f4f 	dsb	sy
200208c0:	4c18      	ldr	r4, [pc, #96]	@ (20020924 <bbm_get_bb+0x84>)
200208c2:	441a      	add	r2, r3
200208c4:	f8c4 325c 	str.w	r3, [r4, #604]	@ 0x25c
200208c8:	3320      	adds	r3, #32
200208ca:	1ad0      	subs	r0, r2, r3
200208cc:	2800      	cmp	r0, #0
200208ce:	dcf9      	bgt.n	200208c4 <bbm_get_bb+0x24>
200208d0:	f3bf 8f4f 	dsb	sy
200208d4:	f3bf 8f6f 	isb	sy
200208d8:	07cb      	lsls	r3, r1, #31
200208da:	d51a      	bpl.n	20020912 <bbm_get_bb+0x72>
200208dc:	4b10      	ldr	r3, [pc, #64]	@ (20020920 <bbm_get_bb+0x80>)
200208de:	f893 2083 	ldrb.w	r2, [r3, #131]	@ 0x83
200208e2:	b1b2      	cbz	r2, 20020912 <bbm_get_bb+0x72>
200208e4:	6e5b      	ldr	r3, [r3, #100]	@ 0x64
200208e6:	f503 5280 	add.w	r2, r3, #4096	@ 0x1000
200208ea:	f003 031f 	and.w	r3, r3, #31
200208ee:	f503 6308 	add.w	r3, r3, #2176	@ 0x880
200208f2:	f022 021f 	bic.w	r2, r2, #31
200208f6:	f3bf 8f4f 	dsb	sy
200208fa:	480a      	ldr	r0, [pc, #40]	@ (20020924 <bbm_get_bb+0x84>)
200208fc:	3b20      	subs	r3, #32
200208fe:	2b00      	cmp	r3, #0
20020900:	f8c0 225c 	str.w	r2, [r0, #604]	@ 0x25c
20020904:	f102 0220 	add.w	r2, r2, #32
20020908:	dcf8      	bgt.n	200208fc <bbm_get_bb+0x5c>
2002090a:	f3bf 8f4f 	dsb	sy
2002090e:	f3bf 8f6f 	isb	sy
20020912:	4805      	ldr	r0, [pc, #20]	@ (20020928 <bbm_get_bb+0x88>)
20020914:	f85d 4b04 	ldr.w	r4, [sp], #4
20020918:	f002 be63 	b.w	200235e2 <HAL_NAND_GET_BADBLK>
2002091c:	20042c04 	.word	0x20042c04
20020920:	20046f70 	.word	0x20046f70
20020924:	e000ed00 	.word	0xe000ed00
20020928:	20046fc4 	.word	0x20046fc4

2002092c <boot_device_init>:
2002092c:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
20020930:	b08c      	sub	sp, #48	@ 0x30
20020932:	f001 fded 	bl	20022510 <HAL_HPAON_EnableXT48>
20020936:	2101      	movs	r1, #1
20020938:	2000      	movs	r0, #0
2002093a:	f003 ffb7 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
2002093e:	2101      	movs	r1, #1
20020940:	200c      	movs	r0, #12
20020942:	f003 ffb3 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20020946:	2001      	movs	r0, #1
20020948:	f003 fe5c 	bl	20024604 <HAL_PMU_EnableDLL>
2002094c:	4fa3      	ldr	r7, [pc, #652]	@ (20020bdc <boot_device_init+0x2b0>)
2002094e:	2090      	movs	r0, #144	@ 0x90
20020950:	f004 f912 	bl	20024b78 <HAL_RCC_HCPU_ConfigHCLK>
20020954:	48a2      	ldr	r0, [pc, #648]	@ (20020be0 <boot_device_init+0x2b4>)
20020956:	f003 ff71 	bl	2002483c <HAL_RCC_HCPU_EnableDLL2>
2002095a:	783b      	ldrb	r3, [r7, #0]
2002095c:	4ca1      	ldr	r4, [pc, #644]	@ (20020be4 <boot_device_init+0x2b8>)
2002095e:	2b06      	cmp	r3, #6
20020960:	f200 8137 	bhi.w	20020bd2 <boot_device_init+0x2a6>
20020964:	e8df f013 	tbh	[pc, r3, lsl #1]
20020968:	00440007 	.word	0x00440007
2002096c:	009f0044 	.word	0x009f0044
20020970:	011b009f 	.word	0x011b009f
20020974:	012a      	.short	0x012a
20020976:	2006      	movs	r0, #6
20020978:	4e9b      	ldr	r6, [pc, #620]	@ (20020be8 <boot_device_init+0x2bc>)
2002097a:	f000 ff3d 	bl	200217f8 <BSP_SetFlash2DIV>
2002097e:	ad02      	add	r5, sp, #8
20020980:	2102      	movs	r1, #2
20020982:	2006      	movs	r0, #6
20020984:	f003 ff92 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20020988:	ce0f      	ldmia	r6!, {r0, r1, r2, r3}
2002098a:	c50f      	stmia	r5!, {r0, r1, r2, r3}
2002098c:	6833      	ldr	r3, [r6, #0]
2002098e:	2210      	movs	r2, #16
20020990:	2100      	movs	r1, #0
20020992:	602b      	str	r3, [r5, #0]
20020994:	a808      	add	r0, sp, #32
20020996:	f005 fcdd 	bl	20026354 <memset>
2002099a:	4b94      	ldr	r3, [pc, #592]	@ (20020bec <boot_device_init+0x2c0>)
2002099c:	2601      	movs	r6, #1
2002099e:	9307      	str	r3, [sp, #28]
200209a0:	2333      	movs	r3, #51	@ 0x33
200209a2:	960a      	str	r6, [sp, #40]	@ 0x28
200209a4:	f88d 3024 	strb.w	r3, [sp, #36]	@ 0x24
200209a8:	f7ff fce6 	bl	20020378 <board_pinmux_mpi2>
200209ac:	2302      	movs	r3, #2
200209ae:	4d90      	ldr	r5, [pc, #576]	@ (20020bf0 <boot_device_init+0x2c4>)
200209b0:	9303      	str	r3, [sp, #12]
200209b2:	4b90      	ldr	r3, [pc, #576]	@ (20020bf4 <boot_device_init+0x2c8>)
200209b4:	2000      	movs	r0, #0
200209b6:	6023      	str	r3, [r4, #0]
200209b8:	f001 f867 	bl	20021a8a <HAL_Delay_us>
200209bc:	f885 6099 	strb.w	r6, [r5, #153]	@ 0x99
200209c0:	f000 ff08 	bl	200217d4 <BSP_GetFlash2DIV>
200209c4:	f105 0654 	add.w	r6, r5, #84	@ 0x54
200209c8:	4a8b      	ldr	r2, [pc, #556]	@ (20020bf8 <boot_device_init+0x2cc>)
200209ca:	9000      	str	r0, [sp, #0]
200209cc:	ab07      	add	r3, sp, #28
200209ce:	4630      	mov	r0, r6
200209d0:	a902      	add	r1, sp, #8
200209d2:	f002 ffbf 	bl	20023954 <HAL_FLASH_Init>
200209d6:	4b89      	ldr	r3, [pc, #548]	@ (20020bfc <boot_device_init+0x2d0>)
200209d8:	4a89      	ldr	r2, [pc, #548]	@ (20020c00 <boot_device_init+0x2d4>)
200209da:	601a      	str	r2, [r3, #0]
200209dc:	4a89      	ldr	r2, [pc, #548]	@ (20020c04 <boot_device_init+0x2d8>)
200209de:	4b8a      	ldr	r3, [pc, #552]	@ (20020c08 <boot_device_init+0x2dc>)
200209e0:	601a      	str	r2, [r3, #0]
200209e2:	f8d5 209c 	ldr.w	r2, [r5, #156]	@ 0x9c
200209e6:	4b89      	ldr	r3, [pc, #548]	@ (20020c0c <boot_device_init+0x2e0>)
200209e8:	601a      	str	r2, [r3, #0]
200209ea:	4b89      	ldr	r3, [pc, #548]	@ (20020c10 <boot_device_init+0x2e4>)
200209ec:	601e      	str	r6, [r3, #0]
200209ee:	e037      	b.n	20020a60 <boot_device_init+0x134>
200209f0:	2006      	movs	r0, #6
200209f2:	4e88      	ldr	r6, [pc, #544]	@ (20020c14 <boot_device_init+0x2e8>)
200209f4:	f000 fefa 	bl	200217ec <BSP_SetFlash1DIV>
200209f8:	ad02      	add	r5, sp, #8
200209fa:	2102      	movs	r1, #2
200209fc:	2004      	movs	r0, #4
200209fe:	f003 ff55 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20020a02:	ce0f      	ldmia	r6!, {r0, r1, r2, r3}
20020a04:	c50f      	stmia	r5!, {r0, r1, r2, r3}
20020a06:	6833      	ldr	r3, [r6, #0]
20020a08:	2210      	movs	r2, #16
20020a0a:	602b      	str	r3, [r5, #0]
20020a0c:	2100      	movs	r1, #0
20020a0e:	a808      	add	r0, sp, #32
20020a10:	f005 fca0 	bl	20026354 <memset>
20020a14:	4b80      	ldr	r3, [pc, #512]	@ (20020c18 <boot_device_init+0x2ec>)
20020a16:	4d76      	ldr	r5, [pc, #472]	@ (20020bf0 <boot_device_init+0x2c4>)
20020a18:	9307      	str	r3, [sp, #28]
20020a1a:	2332      	movs	r3, #50	@ 0x32
20020a1c:	f88d 3024 	strb.w	r3, [sp, #36]	@ 0x24
20020a20:	2301      	movs	r3, #1
20020a22:	f885 3045 	strb.w	r3, [r5, #69]	@ 0x45
20020a26:	783b      	ldrb	r3, [r7, #0]
20020a28:	2b01      	cmp	r3, #1
20020a2a:	d139      	bne.n	20020aa0 <boot_device_init+0x174>
20020a2c:	f7ff fc40 	bl	200202b0 <board_pinmux_mpi1_type1>
20020a30:	2302      	movs	r3, #2
20020a32:	9303      	str	r3, [sp, #12]
20020a34:	f000 fec8 	bl	200217c8 <BSP_GetFlash1DIV>
20020a38:	4a78      	ldr	r2, [pc, #480]	@ (20020c1c <boot_device_init+0x2f0>)
20020a3a:	9000      	str	r0, [sp, #0]
20020a3c:	ab07      	add	r3, sp, #28
20020a3e:	486c      	ldr	r0, [pc, #432]	@ (20020bf0 <boot_device_init+0x2c4>)
20020a40:	a902      	add	r1, sp, #8
20020a42:	f002 ff87 	bl	20023954 <HAL_FLASH_Init>
20020a46:	4b6b      	ldr	r3, [pc, #428]	@ (20020bf4 <boot_device_init+0x2c8>)
20020a48:	4a6d      	ldr	r2, [pc, #436]	@ (20020c00 <boot_device_init+0x2d4>)
20020a4a:	6023      	str	r3, [r4, #0]
20020a4c:	4b6b      	ldr	r3, [pc, #428]	@ (20020bfc <boot_device_init+0x2d0>)
20020a4e:	601a      	str	r2, [r3, #0]
20020a50:	4b6d      	ldr	r3, [pc, #436]	@ (20020c08 <boot_device_init+0x2dc>)
20020a52:	4a6c      	ldr	r2, [pc, #432]	@ (20020c04 <boot_device_init+0x2d8>)
20020a54:	601a      	str	r2, [r3, #0]
20020a56:	4b6d      	ldr	r3, [pc, #436]	@ (20020c0c <boot_device_init+0x2e0>)
20020a58:	6caa      	ldr	r2, [r5, #72]	@ 0x48
20020a5a:	601a      	str	r2, [r3, #0]
20020a5c:	4b6c      	ldr	r3, [pc, #432]	@ (20020c10 <boot_device_init+0x2e4>)
20020a5e:	601d      	str	r5, [r3, #0]
20020a60:	6823      	ldr	r3, [r4, #0]
20020a62:	2b00      	cmp	r3, #0
20020a64:	f000 8110 	beq.w	20020c88 <boot_device_init+0x35c>
20020a68:	4e68      	ldr	r6, [pc, #416]	@ (20020c0c <boot_device_init+0x2e0>)
20020a6a:	6830      	ldr	r0, [r6, #0]
20020a6c:	2800      	cmp	r0, #0
20020a6e:	f000 810b 	beq.w	20020c88 <boot_device_init+0x35c>
20020a72:	4d6b      	ldr	r5, [pc, #428]	@ (20020c20 <boot_device_init+0x2f4>)
20020a74:	f642 4210 	movw	r2, #11280	@ 0x2c10
20020a78:	4629      	mov	r1, r5
20020a7a:	4798      	blx	r3
20020a7c:	682a      	ldr	r2, [r5, #0]
20020a7e:	4b69      	ldr	r3, [pc, #420]	@ (20020c24 <boot_device_init+0x2f8>)
20020a80:	7839      	ldrb	r1, [r7, #0]
20020a82:	429a      	cmp	r2, r3
20020a84:	f040 80fb 	bne.w	20020c7e <boot_device_init+0x352>
20020a88:	2904      	cmp	r1, #4
20020a8a:	d105      	bne.n	20020a98 <boot_device_init+0x16c>
20020a8c:	f8d5 30a4 	ldr.w	r3, [r5, #164]	@ 0xa4
20020a90:	1e5a      	subs	r2, r3, #1
20020a92:	3203      	adds	r2, #3
20020a94:	f240 80e2 	bls.w	20020c5c <boot_device_init+0x330>
20020a98:	2001      	movs	r0, #1
20020a9a:	b00c      	add	sp, #48	@ 0x30
20020a9c:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
20020aa0:	f7ff fc38 	bl	20020314 <board_pinmux_mpi1_type2>
20020aa4:	e7c4      	b.n	20020a30 <boot_device_init+0x104>
20020aa6:	2006      	movs	r0, #6
20020aa8:	4e5f      	ldr	r6, [pc, #380]	@ (20020c28 <boot_device_init+0x2fc>)
20020aaa:	f000 feab 	bl	20021804 <BSP_SetFlash3DIV>
20020aae:	ad02      	add	r5, sp, #8
20020ab0:	2102      	movs	r1, #2
20020ab2:	2008      	movs	r0, #8
20020ab4:	f003 fefa 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20020ab8:	ce0f      	ldmia	r6!, {r0, r1, r2, r3}
20020aba:	c50f      	stmia	r5!, {r0, r1, r2, r3}
20020abc:	f897 8000 	ldrb.w	r8, [r7]
20020ac0:	6833      	ldr	r3, [r6, #0]
20020ac2:	f1b8 0a03 	subs.w	sl, r8, #3
20020ac6:	602b      	str	r3, [r5, #0]
20020ac8:	f04f 0210 	mov.w	r2, #16
20020acc:	f04f 0100 	mov.w	r1, #0
20020ad0:	a808      	add	r0, sp, #32
20020ad2:	bf18      	it	ne
20020ad4:	f04f 0a01 	movne.w	sl, #1
20020ad8:	f005 fc3c 	bl	20026354 <memset>
20020adc:	4b4e      	ldr	r3, [pc, #312]	@ (20020c18 <boot_device_init+0x2ec>)
20020ade:	2502      	movs	r5, #2
20020ae0:	9307      	str	r3, [sp, #28]
20020ae2:	2332      	movs	r3, #50	@ 0x32
20020ae4:	950a      	str	r5, [sp, #40]	@ 0x28
20020ae6:	f88d 3024 	strb.w	r3, [sp, #36]	@ 0x24
20020aea:	f7ff fc77 	bl	200203dc <board_pinmux_mpi3>
20020aee:	f1b8 0f03 	cmp.w	r8, #3
20020af2:	9503      	str	r5, [sp, #12]
20020af4:	4d3e      	ldr	r5, [pc, #248]	@ (20020bf0 <boot_device_init+0x2c4>)
20020af6:	d045      	beq.n	20020b84 <boot_device_init+0x258>
20020af8:	4b4c      	ldr	r3, [pc, #304]	@ (20020c2c <boot_device_init+0x300>)
20020afa:	6023      	str	r3, [r4, #0]
20020afc:	9b04      	ldr	r3, [sp, #16]
20020afe:	f103 43a0 	add.w	r3, r3, #1342177280	@ 0x50000000
20020b02:	9304      	str	r3, [sp, #16]
20020b04:	2301      	movs	r3, #1
20020b06:	9306      	str	r3, [sp, #24]
20020b08:	4b49      	ldr	r3, [pc, #292]	@ (20020c30 <boot_device_init+0x304>)
20020b0a:	f8c5 30c4 	str.w	r3, [r5, #196]	@ 0xc4
20020b0e:	f04f 0901 	mov.w	r9, #1
20020b12:	2000      	movs	r0, #0
20020b14:	f000 ffb9 	bl	20021a8a <HAL_Delay_us>
20020b18:	f885 90ed 	strb.w	r9, [r5, #237]	@ 0xed
20020b1c:	f885 a0ec 	strb.w	sl, [r5, #236]	@ 0xec
20020b20:	f000 fe5e 	bl	200217e0 <BSP_GetFlash3DIV>
20020b24:	4a43      	ldr	r2, [pc, #268]	@ (20020c34 <boot_device_init+0x308>)
20020b26:	9000      	str	r0, [sp, #0]
20020b28:	ab07      	add	r3, sp, #28
20020b2a:	4843      	ldr	r0, [pc, #268]	@ (20020c38 <boot_device_init+0x30c>)
20020b2c:	a902      	add	r1, sp, #8
20020b2e:	f002 ff11 	bl	20023954 <HAL_FLASH_Init>
20020b32:	4e41      	ldr	r6, [pc, #260]	@ (20020c38 <boot_device_init+0x30c>)
20020b34:	bb48      	cbnz	r0, 20020b8a <boot_device_init+0x25e>
20020b36:	f1b8 0f03 	cmp.w	r8, #3
20020b3a:	d029      	beq.n	20020b90 <boot_device_init+0x264>
20020b3c:	4630      	mov	r0, r6
20020b3e:	f002 fc84 	bl	2002344a <HAL_NAND_PAGE_SIZE>
20020b42:	f8df a110 	ldr.w	sl, [pc, #272]	@ 20020c54 <boot_device_init+0x328>
20020b46:	f8df 8110 	ldr.w	r8, [pc, #272]	@ 20020c58 <boot_device_init+0x32c>
20020b4a:	f8ca 0000 	str.w	r0, [sl]
20020b4e:	4630      	mov	r0, r6
20020b50:	f002 fd3b 	bl	200235ca <HAL_NAND_BLOCK_SIZE>
20020b54:	4649      	mov	r1, r9
20020b56:	f8c8 0000 	str.w	r0, [r8]
20020b5a:	4630      	mov	r0, r6
20020b5c:	f885 90d6 	strb.w	r9, [r5, #214]	@ 0xd6
20020b60:	f002 fb32 	bl	200231c8 <HAL_NAND_CONF_ECC>
20020b64:	f8da 0000 	ldr.w	r0, [sl]
20020b68:	f004 ff58 	bl	20025a1c <bbm_set_page_size>
20020b6c:	f8d8 0000 	ldr.w	r0, [r8]
20020b70:	f004 ff5a 	bl	20025a28 <bbm_set_blk_size>
20020b74:	4931      	ldr	r1, [pc, #196]	@ (20020c3c <boot_device_init+0x310>)
20020b76:	f8d5 00f4 	ldr.w	r0, [r5, #244]	@ 0xf4
20020b7a:	f004 fdf1 	bl	20025760 <sif_bbm_init>
20020b7e:	f8d5 20f0 	ldr.w	r2, [r5, #240]	@ 0xf0
20020b82:	e730      	b.n	200209e6 <boot_device_init+0xba>
20020b84:	4b1b      	ldr	r3, [pc, #108]	@ (20020bf4 <boot_device_init+0x2c8>)
20020b86:	6023      	str	r3, [r4, #0]
20020b88:	e7c1      	b.n	20020b0e <boot_device_init+0x1e2>
20020b8a:	f1b8 0f03 	cmp.w	r8, #3
20020b8e:	d1f6      	bne.n	20020b7e <boot_device_init+0x252>
20020b90:	4b1a      	ldr	r3, [pc, #104]	@ (20020bfc <boot_device_init+0x2d0>)
20020b92:	4a1b      	ldr	r2, [pc, #108]	@ (20020c00 <boot_device_init+0x2d4>)
20020b94:	601a      	str	r2, [r3, #0]
20020b96:	4b1c      	ldr	r3, [pc, #112]	@ (20020c08 <boot_device_init+0x2dc>)
20020b98:	4a1a      	ldr	r2, [pc, #104]	@ (20020c04 <boot_device_init+0x2d8>)
20020b9a:	601a      	str	r2, [r3, #0]
20020b9c:	e7ef      	b.n	20020b7e <boot_device_init+0x252>
20020b9e:	f7ff fc6b 	bl	20020478 <board_pinmux_sd>
20020ba2:	f000 fb81 	bl	200212a8 <sdio_sd_init>
20020ba6:	2801      	cmp	r0, #1
20020ba8:	d111      	bne.n	20020bce <boot_device_init+0x2a2>
20020baa:	4b25      	ldr	r3, [pc, #148]	@ (20020c40 <boot_device_init+0x314>)
20020bac:	6023      	str	r3, [r4, #0]
20020bae:	4b25      	ldr	r3, [pc, #148]	@ (20020c44 <boot_device_init+0x318>)
20020bb0:	4a16      	ldr	r2, [pc, #88]	@ (20020c0c <boot_device_init+0x2e0>)
20020bb2:	6013      	str	r3, [r2, #0]
20020bb4:	2200      	movs	r2, #0
20020bb6:	4b16      	ldr	r3, [pc, #88]	@ (20020c10 <boot_device_init+0x2e4>)
20020bb8:	601a      	str	r2, [r3, #0]
20020bba:	e751      	b.n	20020a60 <boot_device_init+0x134>
20020bbc:	f7ff fc5c 	bl	20020478 <board_pinmux_sd>
20020bc0:	f000 fa44 	bl	2002104c <sdio_emmc_init>
20020bc4:	4b20      	ldr	r3, [pc, #128]	@ (20020c48 <boot_device_init+0x31c>)
20020bc6:	6018      	str	r0, [r3, #0]
20020bc8:	b908      	cbnz	r0, 20020bce <boot_device_init+0x2a2>
20020bca:	4b20      	ldr	r3, [pc, #128]	@ (20020c4c <boot_device_init+0x320>)
20020bcc:	e7ee      	b.n	20020bac <boot_device_init+0x280>
20020bce:	2300      	movs	r3, #0
20020bd0:	e7ee      	b.n	20020bb0 <boot_device_init+0x284>
20020bd2:	481f      	ldr	r0, [pc, #124]	@ (20020c50 <boot_device_init+0x324>)
20020bd4:	f005 fa68 	bl	200260a8 <iprintf>
20020bd8:	e742      	b.n	20020a60 <boot_device_init+0x134>
20020bda:	bf00      	nop
20020bdc:	20044a24 	.word	0x20044a24
20020be0:	112a8800 	.word	0x112a8800
20020be4:	20046d3c 	.word	0x20046d3c
20020be8:	200271b0 	.word	0x200271b0
20020bec:	5008101c 	.word	0x5008101c
20020bf0:	20046f70 	.word	0x20046f70
20020bf4:	20020621 	.word	0x20020621
20020bf8:	20046db0 	.word	0x20046db0
20020bfc:	20046d38 	.word	0x20046d38
20020c00:	2002059d 	.word	0x2002059d
20020c04:	20020549 	.word	0x20020549
20020c08:	20046d34 	.word	0x20046d34
20020c0c:	20046d2c 	.word	0x20046d2c
20020c10:	20046d30 	.word	0x20046d30
20020c14:	200271c4 	.word	0x200271c4
20020c18:	50081008 	.word	0x50081008
20020c1c:	20046d40 	.word	0x20046d40
20020c20:	20047138 	.word	0x20047138
20020c24:	53454346 	.word	0x53454346
20020c28:	200271d8 	.word	0x200271d8
20020c2c:	20020635 	.word	0x20020635
20020c30:	20045aac 	.word	0x20045aac
20020c34:	20046e20 	.word	0x20046e20
20020c38:	20047018 	.word	0x20047018
20020c3c:	20044a2c 	.word	0x20044a2c
20020c40:	200206b5 	.word	0x200206b5
20020c44:	64001000 	.word	0x64001000
20020c48:	20044a28 	.word	0x20044a28
20020c4c:	20020745 	.word	0x20020745
20020c50:	20026ba8 	.word	0x20026ba8
20020c54:	20042c04 	.word	0x20042c04
20020c58:	20042c00 	.word	0x20042c00
20020c5c:	4a0c      	ldr	r2, [pc, #48]	@ (20020c90 <boot_device_init+0x364>)
20020c5e:	4629      	mov	r1, r5
20020c60:	6013      	str	r3, [r2, #0]
20020c62:	4b0c      	ldr	r3, [pc, #48]	@ (20020c94 <boot_device_init+0x368>)
20020c64:	6830      	ldr	r0, [r6, #0]
20020c66:	681a      	ldr	r2, [r3, #0]
20020c68:	f892 302c 	ldrb.w	r3, [r2, #44]	@ 0x2c
20020c6c:	f043 0301 	orr.w	r3, r3, #1
20020c70:	f882 302c 	strb.w	r3, [r2, #44]	@ 0x2c
20020c74:	f642 4210 	movw	r2, #11280	@ 0x2c10
20020c78:	6823      	ldr	r3, [r4, #0]
20020c7a:	4798      	blx	r3
20020c7c:	e70c      	b.n	20020a98 <boot_device_init+0x16c>
20020c7e:	4806      	ldr	r0, [pc, #24]	@ (20020c98 <boot_device_init+0x36c>)
20020c80:	f005 fa12 	bl	200260a8 <iprintf>
20020c84:	2000      	movs	r0, #0
20020c86:	e708      	b.n	20020a9a <boot_device_init+0x16e>
20020c88:	7839      	ldrb	r1, [r7, #0]
20020c8a:	4804      	ldr	r0, [pc, #16]	@ (20020c9c <boot_device_init+0x370>)
20020c8c:	e7f8      	b.n	20020c80 <boot_device_init+0x354>
20020c8e:	bf00      	nop
20020c90:	20042c04 	.word	0x20042c04
20020c94:	20046d30 	.word	0x20046d30
20020c98:	20026bbc 	.word	0x20026bbc
20020c9c:	20026be2 	.word	0x20026be2

20020ca0 <sifli_hw_efuse_load_bank0>:
20020ca0:	2220      	movs	r2, #32
20020ca2:	b508      	push	{r3, lr}
20020ca4:	4904      	ldr	r1, [pc, #16]	@ (20020cb8 <sifli_hw_efuse_load_bank0+0x18>)
20020ca6:	2000      	movs	r0, #0
20020ca8:	f001 fbda 	bl	20022460 <HAL_EFUSE_Read>
20020cac:	2800      	cmp	r0, #0
20020cae:	4802      	ldr	r0, [pc, #8]	@ (20020cb8 <sifli_hw_efuse_load_bank0+0x18>)
20020cb0:	bf08      	it	eq
20020cb2:	2000      	moveq	r0, #0
20020cb4:	bd08      	pop	{r3, pc}
20020cb6:	bf00      	nop
20020cb8:	20047114 	.word	0x20047114

20020cbc <update_sec_flash>:
20020cbc:	b570      	push	{r4, r5, r6, lr}
20020cbe:	4604      	mov	r4, r0
20020cc0:	4b08      	ldr	r3, [pc, #32]	@ (20020ce4 <update_sec_flash+0x28>)
20020cc2:	f44f 5140 	mov.w	r1, #12288	@ 0x3000
20020cc6:	681d      	ldr	r5, [r3, #0]
20020cc8:	4b07      	ldr	r3, [pc, #28]	@ (20020ce8 <update_sec_flash+0x2c>)
20020cca:	4628      	mov	r0, r5
20020ccc:	681b      	ldr	r3, [r3, #0]
20020cce:	4798      	blx	r3
20020cd0:	4b06      	ldr	r3, [pc, #24]	@ (20020cec <update_sec_flash+0x30>)
20020cd2:	4621      	mov	r1, r4
20020cd4:	4628      	mov	r0, r5
20020cd6:	e8bd 4070 	ldmia.w	sp!, {r4, r5, r6, lr}
20020cda:	f642 4210 	movw	r2, #11280	@ 0x2c10
20020cde:	681b      	ldr	r3, [r3, #0]
20020ce0:	4718      	bx	r3
20020ce2:	bf00      	nop
20020ce4:	20046d2c 	.word	0x20046d2c
20020ce8:	20046d34 	.word	0x20046d34
20020cec:	20046d3c 	.word	0x20046d3c

20020cf0 <boot_images_help>:
20020cf0:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20020cf4:	4b62      	ldr	r3, [pc, #392]	@ (20020e80 <boot_images_help+0x190>)
20020cf6:	f8df a1b4 	ldr.w	sl, [pc, #436]	@ 20020eac <boot_images_help+0x1bc>
20020cfa:	781b      	ldrb	r3, [r3, #0]
20020cfc:	4e61      	ldr	r6, [pc, #388]	@ (20020e84 <boot_images_help+0x194>)
20020cfe:	b087      	sub	sp, #28
20020d00:	f8df 91ac 	ldr.w	r9, [pc, #428]	@ 20020eb0 <boot_images_help+0x1c0>
20020d04:	9300      	str	r3, [sp, #0]
20020d06:	f8d9 3000 	ldr.w	r3, [r9]
20020d0a:	4652      	mov	r2, sl
20020d0c:	6831      	ldr	r1, [r6, #0]
20020d0e:	485e      	ldr	r0, [pc, #376]	@ (20020e88 <boot_images_help+0x198>)
20020d10:	f005 f9ca 	bl	200260a8 <iprintf>
20020d14:	6833      	ldr	r3, [r6, #0]
20020d16:	4553      	cmp	r3, sl
20020d18:	d161      	bne.n	20020dde <boot_images_help+0xee>
20020d1a:	2300      	movs	r3, #0
20020d1c:	f8df b194 	ldr.w	fp, [pc, #404]	@ 20020eb4 <boot_images_help+0x1c4>
20020d20:	2208      	movs	r2, #8
20020d22:	a904      	add	r1, sp, #16
20020d24:	e9cd 3304 	strd	r3, r3, [sp, #16]
20020d28:	4858      	ldr	r0, [pc, #352]	@ (20020e8c <boot_images_help+0x19c>)
20020d2a:	f8db 3000 	ldr.w	r3, [fp]
20020d2e:	4798      	blx	r3
20020d30:	2008      	movs	r0, #8
20020d32:	f007 fa8b 	bl	2002824c <HAL_Get_backup>
20020d36:	4605      	mov	r5, r0
20020d38:	2005      	movs	r0, #5
20020d3a:	f007 fa87 	bl	2002824c <HAL_Get_backup>
20020d3e:	f8df 8178 	ldr.w	r8, [pc, #376]	@ 20020eb8 <boot_images_help+0x1c8>
20020d42:	f8d9 4000 	ldr.w	r4, [r9]
20020d46:	4952      	ldr	r1, [pc, #328]	@ (20020e90 <boot_images_help+0x1a0>)
20020d48:	f642 4210 	movw	r2, #11280	@ 0x2c10
20020d4c:	f8db 3000 	ldr.w	r3, [fp]
20020d50:	4607      	mov	r7, r0
20020d52:	f8c8 1000 	str.w	r1, [r8]
20020d56:	4620      	mov	r0, r4
20020d58:	f506 5600 	add.w	r6, r6, #8192	@ 0x2000
20020d5c:	4798      	blx	r3
20020d5e:	f8d6 bc08 	ldr.w	fp, [r6, #3080]	@ 0xc08
20020d62:	f504 52a0 	add.w	r2, r4, #5120	@ 0x1400
20020d66:	4593      	cmp	fp, r2
20020d68:	d162      	bne.n	20020e30 <boot_images_help+0x140>
20020d6a:	b2eb      	uxtb	r3, r5
20020d6c:	2b04      	cmp	r3, #4
20020d6e:	d039      	beq.n	20020de4 <boot_images_help+0xf4>
20020d70:	2b06      	cmp	r3, #6
20020d72:	d04d      	beq.n	20020e10 <boot_images_help+0x120>
20020d74:	2b01      	cmp	r3, #1
20020d76:	d156      	bne.n	20020e26 <boot_images_help+0x136>
20020d78:	2005      	movs	r0, #5
20020d7a:	f007 fa67 	bl	2002824c <HAL_Get_backup>
20020d7e:	2802      	cmp	r0, #2
20020d80:	d006      	beq.n	20020d90 <boot_images_help+0xa0>
20020d82:	9b04      	ldr	r3, [sp, #16]
20020d84:	4553      	cmp	r3, sl
20020d86:	d106      	bne.n	20020d96 <boot_images_help+0xa6>
20020d88:	f89d 3015 	ldrb.w	r3, [sp, #21]
20020d8c:	2b7f      	cmp	r3, #127	@ 0x7f
20020d8e:	d102      	bne.n	20020d96 <boot_images_help+0xa6>
20020d90:	4b40      	ldr	r3, [pc, #256]	@ (20020e94 <boot_images_help+0x1a4>)
20020d92:	f8c6 3c08 	str.w	r3, [r6, #3080]	@ 0xc08
20020d96:	f7ff fbc7 	bl	20020528 <board_init_psram>
20020d9a:	483f      	ldr	r0, [pc, #252]	@ (20020e98 <boot_images_help+0x1a8>)
20020d9c:	f005 f9ec 	bl	20026178 <puts>
20020da0:	f8d6 1200 	ldr.w	r1, [r6, #512]	@ 0x200
20020da4:	1c4a      	adds	r2, r1, #1
20020da6:	d008      	beq.n	20020dba <boot_images_help+0xca>
20020da8:	483c      	ldr	r0, [pc, #240]	@ (20020e9c <boot_images_help+0x1ac>)
20020daa:	f005 f97d 	bl	200260a8 <iprintf>
20020dae:	200b      	movs	r0, #11
20020db0:	f000 fc46 	bl	20021640 <dfu_boot_img_in_flash>
20020db4:	483a      	ldr	r0, [pc, #232]	@ (20020ea0 <boot_images_help+0x1b0>)
20020db6:	f005 f9df 	bl	20026178 <puts>
20020dba:	f8d6 2c08 	ldr.w	r2, [r6, #3080]	@ 0xc08
20020dbe:	1c53      	adds	r3, r2, #1
20020dc0:	d05a      	beq.n	20020e78 <boot_images_help+0x188>
20020dc2:	f8d9 4000 	ldr.w	r4, [r9]
20020dc6:	4837      	ldr	r0, [pc, #220]	@ (20020ea4 <boot_images_help+0x1b4>)
20020dc8:	1b14      	subs	r4, r2, r4
20020dca:	f5a4 5480 	sub.w	r4, r4, #4096	@ 0x1000
20020dce:	0a64      	lsrs	r4, r4, #9
20020dd0:	3402      	adds	r4, #2
20020dd2:	4621      	mov	r1, r4
20020dd4:	f005 f968 	bl	200260a8 <iprintf>
20020dd8:	4620      	mov	r0, r4
20020dda:	f000 fc31 	bl	20021640 <dfu_boot_img_in_flash>
20020dde:	b007      	add	sp, #28
20020de0:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
20020de4:	2008      	movs	r0, #8
20020de6:	f504 54e0 	add.w	r4, r4, #7168	@ 0x1c00
20020dea:	2106      	movs	r1, #6
20020dec:	f8c6 4c08 	str.w	r4, [r6, #3080]	@ 0xc08
20020df0:	f007 fa26 	bl	20028240 <HAL_Set_backup>
20020df4:	f8d8 0000 	ldr.w	r0, [r8]
20020df8:	f500 5300 	add.w	r3, r0, #8192	@ 0x2000
20020dfc:	f8c3 4c08 	str.w	r4, [r3, #3080]	@ 0xc08
20020e00:	b11f      	cbz	r7, 20020e0a <boot_images_help+0x11a>
20020e02:	f500 5380 	add.w	r3, r0, #4096	@ 0x1000
20020e06:	f8c3 7c00 	str.w	r7, [r3, #3072]	@ 0xc00
20020e0a:	f7ff ff57 	bl	20020cbc <update_sec_flash>
20020e0e:	e7b3      	b.n	20020d78 <boot_images_help+0x88>
20020e10:	2101      	movs	r1, #1
20020e12:	2008      	movs	r0, #8
20020e14:	f007 fa14 	bl	20028240 <HAL_Set_backup>
20020e18:	f8d8 0000 	ldr.w	r0, [r8]
20020e1c:	f500 5300 	add.w	r3, r0, #8192	@ 0x2000
20020e20:	f8c3 bc08 	str.w	fp, [r3, #3080]	@ 0xc08
20020e24:	e7f1      	b.n	20020e0a <boot_images_help+0x11a>
20020e26:	2101      	movs	r1, #1
20020e28:	2008      	movs	r0, #8
20020e2a:	f007 fa09 	bl	20028240 <HAL_Set_backup>
20020e2e:	e7a3      	b.n	20020d78 <boot_images_help+0x88>
20020e30:	f504 54e0 	add.w	r4, r4, #7168	@ 0x1c00
20020e34:	45a3      	cmp	fp, r4
20020e36:	d19f      	bne.n	20020d78 <boot_images_help+0x88>
20020e38:	b2eb      	uxtb	r3, r5
20020e3a:	2b03      	cmp	r3, #3
20020e3c:	d005      	beq.n	20020e4a <boot_images_help+0x15a>
20020e3e:	2b05      	cmp	r3, #5
20020e40:	d018      	beq.n	20020e74 <boot_images_help+0x184>
20020e42:	2b02      	cmp	r3, #2
20020e44:	d098      	beq.n	20020d78 <boot_images_help+0x88>
20020e46:	2102      	movs	r1, #2
20020e48:	e7ee      	b.n	20020e28 <boot_images_help+0x138>
20020e4a:	2008      	movs	r0, #8
20020e4c:	2105      	movs	r1, #5
20020e4e:	f8c6 2c08 	str.w	r2, [r6, #3080]	@ 0xc08
20020e52:	9203      	str	r2, [sp, #12]
20020e54:	f007 f9f4 	bl	20028240 <HAL_Set_backup>
20020e58:	f8d8 0000 	ldr.w	r0, [r8]
20020e5c:	9a03      	ldr	r2, [sp, #12]
20020e5e:	f500 5300 	add.w	r3, r0, #8192	@ 0x2000
20020e62:	f8c3 2c08 	str.w	r2, [r3, #3080]	@ 0xc08
20020e66:	2f00      	cmp	r7, #0
20020e68:	d0cf      	beq.n	20020e0a <boot_images_help+0x11a>
20020e6a:	f500 5380 	add.w	r3, r0, #4096	@ 0x1000
20020e6e:	f8c3 7400 	str.w	r7, [r3, #1024]	@ 0x400
20020e72:	e7ca      	b.n	20020e0a <boot_images_help+0x11a>
20020e74:	2102      	movs	r1, #2
20020e76:	e7cc      	b.n	20020e12 <boot_images_help+0x122>
20020e78:	480b      	ldr	r0, [pc, #44]	@ (20020ea8 <boot_images_help+0x1b8>)
20020e7a:	f005 f97d 	bl	20026178 <puts>
20020e7e:	e7ae      	b.n	20020dde <boot_images_help+0xee>
20020e80:	20044a24 	.word	0x20044a24
20020e84:	20047138 	.word	0x20047138
20020e88:	20026c04 	.word	0x20026c04
20020e8c:	143c0000 	.word	0x143c0000
20020e90:	20049d4c 	.word	0x20049d4c
20020e94:	14001000 	.word	0x14001000
20020e98:	20026c57 	.word	0x20026c57
20020e9c:	20026c6c 	.word	0x20026c6c
20020ea0:	20026c8e 	.word	0x20026c8e
20020ea4:	20026ca0 	.word	0x20026ca0
20020ea8:	20026cc6 	.word	0x20026cc6
20020eac:	53454346 	.word	0x53454346
20020eb0:	20046d2c 	.word	0x20046d2c
20020eb4:	20046d3c 	.word	0x20046d3c
20020eb8:	20049d48 	.word	0x20049d48

20020ebc <_write>:
20020ebc:	2802      	cmp	r0, #2
20020ebe:	b510      	push	{r4, lr}
20020ec0:	4614      	mov	r4, r2
20020ec2:	dc04      	bgt.n	20020ece <_write+0x12>
20020ec4:	4803      	ldr	r0, [pc, #12]	@ (20020ed4 <_write+0x18>)
20020ec6:	f7ff f9e5 	bl	20020294 <boot_uart_tx>
20020eca:	4620      	mov	r0, r4
20020ecc:	bd10      	pop	{r4, pc}
20020ece:	f04f 34ff 	mov.w	r4, #4294967295
20020ed2:	e7fa      	b.n	20020eca <_write+0xe>
20020ed4:	50084000 	.word	0x50084000

20020ed8 <entry>:
20020ed8:	b508      	push	{r3, lr}
20020eda:	f000 fb89 	bl	200215f0 <sboot_init>
20020ede:	f7ff fb16 	bl	2002050e <board_init>
20020ee2:	f7ff fb0d 	bl	20020500 <board_boot_from>
20020ee6:	4b04      	ldr	r3, [pc, #16]	@ (20020ef8 <entry+0x20>)
20020ee8:	7018      	strb	r0, [r3, #0]
20020eea:	f7ff fd1f 	bl	2002092c <boot_device_init>
20020eee:	b108      	cbz	r0, 20020ef4 <entry+0x1c>
20020ef0:	f7ff fefe 	bl	20020cf0 <boot_images_help>
20020ef4:	e7fe      	b.n	20020ef4 <entry+0x1c>
20020ef6:	bf00      	nop
20020ef8:	20044a24 	.word	0x20044a24

20020efc <sd1_init>:
20020efc:	b510      	push	{r4, lr}
20020efe:	f04f 44a0 	mov.w	r4, #1342177280	@ 0x50000000
20020f02:	68e3      	ldr	r3, [r4, #12]
20020f04:	2064      	movs	r0, #100	@ 0x64
20020f06:	f023 0310 	bic.w	r3, r3, #16
20020f0a:	60e3      	str	r3, [r4, #12]
20020f0c:	f000 fdbd 	bl	20021a8a <HAL_Delay_us>
20020f10:	f44f 7280 	mov.w	r2, #256	@ 0x100
20020f14:	68e3      	ldr	r3, [r4, #12]
20020f16:	f043 0310 	orr.w	r3, r3, #16
20020f1a:	60e3      	str	r3, [r4, #12]
20020f1c:	4b02      	ldr	r3, [pc, #8]	@ (20020f28 <sd1_init+0x2c>)
20020f1e:	631a      	str	r2, [r3, #48]	@ 0x30
20020f20:	2200      	movs	r2, #0
20020f22:	63da      	str	r2, [r3, #60]	@ 0x3c
20020f24:	bd10      	pop	{r4, pc}
20020f26:	bf00      	nop
20020f28:	50045000 	.word	0x50045000

20020f2c <sd1_wait_cmd>:
20020f2c:	4b08      	ldr	r3, [pc, #32]	@ (20020f50 <sd1_wait_cmd+0x24>)
20020f2e:	681a      	ldr	r2, [r3, #0]
20020f30:	f012 0f0a 	tst.w	r2, #10
20020f34:	d0fb      	beq.n	20020f2e <sd1_wait_cmd+0x2>
20020f36:	2202      	movs	r2, #2
20020f38:	601a      	str	r2, [r3, #0]
20020f3a:	681a      	ldr	r2, [r3, #0]
20020f3c:	0712      	lsls	r2, r2, #28
20020f3e:	bf5f      	itttt	pl
20020f40:	6818      	ldrpl	r0, [r3, #0]
20020f42:	f3c0 0080 	ubfxpl	r0, r0, #2, #1
20020f46:	0040      	lslpl	r0, r0, #1
20020f48:	b2c0      	uxtbpl	r0, r0
20020f4a:	bf48      	it	mi
20020f4c:	2001      	movmi	r0, #1
20020f4e:	4770      	bx	lr
20020f50:	50045000 	.word	0x50045000

20020f54 <sd1_send_cmd>:
20020f54:	b538      	push	{r3, r4, r5, lr}
20020f56:	4604      	mov	r4, r0
20020f58:	460d      	mov	r5, r1
20020f5a:	4b11      	ldr	r3, [pc, #68]	@ (20020fa0 <sd1_send_cmd+0x4c>)
20020f5c:	6818      	ldr	r0, [r3, #0]
20020f5e:	f000 fd94 	bl	20021a8a <HAL_Delay_us>
20020f62:	4b10      	ldr	r3, [pc, #64]	@ (20020fa4 <sd1_send_cmd+0x50>)
20020f64:	2c0f      	cmp	r4, #15
20020f66:	609d      	str	r5, [r3, #8]
20020f68:	ea4f 4384 	mov.w	r3, r4, lsl #18
20020f6c:	d815      	bhi.n	20020f9a <sd1_send_cmd+0x46>
20020f6e:	2201      	movs	r2, #1
20020f70:	f248 0111 	movw	r1, #32785	@ 0x8011
20020f74:	40a2      	lsls	r2, r4
20020f76:	420a      	tst	r2, r1
20020f78:	d105      	bne.n	20020f86 <sd1_send_cmd+0x32>
20020f7a:	f240 6104 	movw	r1, #1540	@ 0x604
20020f7e:	420a      	tst	r2, r1
20020f80:	d00b      	beq.n	20020f9a <sd1_send_cmd+0x46>
20020f82:	f443 3340 	orr.w	r3, r3, #196608	@ 0x30000
20020f86:	4a07      	ldr	r2, [pc, #28]	@ (20020fa4 <sd1_send_cmd+0x50>)
20020f88:	f443 7380 	orr.w	r3, r3, #256	@ 0x100
20020f8c:	f043 0301 	orr.w	r3, r3, #1
20020f90:	6053      	str	r3, [r2, #4]
20020f92:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
20020f96:	f7ff bfc9 	b.w	20020f2c <sd1_wait_cmd>
20020f9a:	f443 3380 	orr.w	r3, r3, #65536	@ 0x10000
20020f9e:	e7f2      	b.n	20020f86 <sd1_send_cmd+0x32>
20020fa0:	20042c08 	.word	0x20042c08
20020fa4:	50045000 	.word	0x50045000

20020fa8 <sd1_send_acmd>:
20020fa8:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20020faa:	4605      	mov	r5, r0
20020fac:	460f      	mov	r7, r1
20020fae:	2037      	movs	r0, #55	@ 0x37
20020fb0:	0411      	lsls	r1, r2, #16
20020fb2:	f7ff ffcf 	bl	20020f54 <sd1_send_cmd>
20020fb6:	4604      	mov	r4, r0
20020fb8:	b968      	cbnz	r0, 20020fd6 <sd1_send_acmd+0x2e>
20020fba:	4b08      	ldr	r3, [pc, #32]	@ (20020fdc <sd1_send_acmd+0x34>)
20020fbc:	4e08      	ldr	r6, [pc, #32]	@ (20020fe0 <sd1_send_acmd+0x38>)
20020fbe:	ea43 4385 	orr.w	r3, r3, r5, lsl #18
20020fc2:	60b7      	str	r7, [r6, #8]
20020fc4:	6073      	str	r3, [r6, #4]
20020fc6:	f7ff ffb1 	bl	20020f2c <sd1_wait_cmd>
20020fca:	2802      	cmp	r0, #2
20020fcc:	d104      	bne.n	20020fd8 <sd1_send_acmd+0x30>
20020fce:	2d29      	cmp	r5, #41	@ 0x29
20020fd0:	d102      	bne.n	20020fd8 <sd1_send_acmd+0x30>
20020fd2:	2304      	movs	r3, #4
20020fd4:	6033      	str	r3, [r6, #0]
20020fd6:	4620      	mov	r0, r4
20020fd8:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20020fda:	bf00      	nop
20020fdc:	00010101 	.word	0x00010101
20020fe0:	50045000 	.word	0x50045000

20020fe4 <sd1_get_rsp>:
20020fe4:	b530      	push	{r4, r5, lr}
20020fe6:	4c06      	ldr	r4, [pc, #24]	@ (20021000 <sd1_get_rsp+0x1c>)
20020fe8:	68e5      	ldr	r5, [r4, #12]
20020fea:	7005      	strb	r5, [r0, #0]
20020fec:	6920      	ldr	r0, [r4, #16]
20020fee:	6008      	str	r0, [r1, #0]
20020ff0:	6961      	ldr	r1, [r4, #20]
20020ff2:	6011      	str	r1, [r2, #0]
20020ff4:	69a2      	ldr	r2, [r4, #24]
20020ff6:	601a      	str	r2, [r3, #0]
20020ff8:	69e2      	ldr	r2, [r4, #28]
20020ffa:	9b03      	ldr	r3, [sp, #12]
20020ffc:	601a      	str	r2, [r3, #0]
20020ffe:	bd30      	pop	{r4, r5, pc}
20021000:	50045000 	.word	0x50045000

20021004 <sd1_read>:
20021004:	f04f 33ff 	mov.w	r3, #4294967295
20021008:	4a04      	ldr	r2, [pc, #16]	@ (2002101c <sd1_read+0x18>)
2002100a:	eb03 2341 	add.w	r3, r3, r1, lsl #9
2002100e:	6293      	str	r3, [r2, #40]	@ 0x28
20021010:	4b03      	ldr	r3, [pc, #12]	@ (20021020 <sd1_read+0x1c>)
20021012:	ea43 23c0 	orr.w	r3, r3, r0, lsl #11
20021016:	6253      	str	r3, [r2, #36]	@ 0x24
20021018:	4770      	bx	lr
2002101a:	bf00      	nop
2002101c:	50045000 	.word	0x50045000
20021020:	01ff0301 	.word	0x01ff0301

20021024 <sd1_wait_read>:
20021024:	4b08      	ldr	r3, [pc, #32]	@ (20021048 <sd1_wait_read+0x24>)
20021026:	681a      	ldr	r2, [r3, #0]
20021028:	f012 0fe0 	tst.w	r2, #224	@ 0xe0
2002102c:	d0fb      	beq.n	20021026 <sd1_wait_read+0x2>
2002102e:	2220      	movs	r2, #32
20021030:	601a      	str	r2, [r3, #0]
20021032:	681a      	ldr	r2, [r3, #0]
20021034:	0612      	lsls	r2, r2, #24
20021036:	bf5f      	itttt	pl
20021038:	6818      	ldrpl	r0, [r3, #0]
2002103a:	f3c0 1080 	ubfxpl	r0, r0, #6, #1
2002103e:	0040      	lslpl	r0, r0, #1
20021040:	b2c0      	uxtbpl	r0, r0
20021042:	bf48      	it	mi
20021044:	2001      	movmi	r0, #1
20021046:	4770      	bx	lr
20021048:	50045000 	.word	0x50045000

2002104c <sdio_emmc_init>:
2002104c:	b530      	push	{r4, r5, lr}
2002104e:	b08d      	sub	sp, #52	@ 0x34
20021050:	f7ff ff54 	bl	20020efc <sd1_init>
20021054:	4c6c      	ldr	r4, [pc, #432]	@ (20021208 <sdio_emmc_init+0x1bc>)
20021056:	4b6d      	ldr	r3, [pc, #436]	@ (2002120c <sdio_emmc_init+0x1c0>)
20021058:	2500      	movs	r5, #0
2002105a:	6323      	str	r3, [r4, #48]	@ 0x30
2002105c:	6b23      	ldr	r3, [r4, #48]	@ 0x30
2002105e:	f44f 70fa 	mov.w	r0, #500	@ 0x1f4
20021062:	f043 0302 	orr.w	r3, r3, #2
20021066:	6323      	str	r3, [r4, #48]	@ 0x30
20021068:	f44f 2300 	mov.w	r3, #524288	@ 0x80000
2002106c:	62e5      	str	r5, [r4, #44]	@ 0x2c
2002106e:	6223      	str	r3, [r4, #32]
20021070:	f000 fd0b 	bl	20021a8a <HAL_Delay_us>
20021074:	4629      	mov	r1, r5
20021076:	4628      	mov	r0, r5
20021078:	f7ff ff6c 	bl	20020f54 <sd1_send_cmd>
2002107c:	2301      	movs	r3, #1
2002107e:	65e3      	str	r3, [r4, #92]	@ 0x5c
20021080:	6de3      	ldr	r3, [r4, #92]	@ 0x5c
20021082:	0799      	lsls	r1, r3, #30
20021084:	d5fc      	bpl.n	20021080 <sdio_emmc_init+0x34>
20021086:	6be3      	ldr	r3, [r4, #60]	@ 0x3c
20021088:	f043 0320 	orr.w	r3, r3, #32
2002108c:	63e3      	str	r3, [r4, #60]	@ 0x3c
2002108e:	4960      	ldr	r1, [pc, #384]	@ (20021210 <sdio_emmc_init+0x1c4>)
20021090:	2001      	movs	r0, #1
20021092:	ad07      	add	r5, sp, #28
20021094:	f7ff ff5e 	bl	20020f54 <sd1_send_cmd>
20021098:	ab06      	add	r3, sp, #24
2002109a:	aa05      	add	r2, sp, #20
2002109c:	a904      	add	r1, sp, #16
2002109e:	f10d 000f 	add.w	r0, sp, #15
200210a2:	9500      	str	r5, [sp, #0]
200210a4:	f7ff ff9e 	bl	20020fe4 <sd1_get_rsp>
200210a8:	2014      	movs	r0, #20
200210aa:	f000 fcee 	bl	20021a8a <HAL_Delay_us>
200210ae:	9b04      	ldr	r3, [sp, #16]
200210b0:	2b00      	cmp	r3, #0
200210b2:	daec      	bge.n	2002108e <sdio_emmc_init+0x42>
200210b4:	4a57      	ldr	r2, [pc, #348]	@ (20021214 <sdio_emmc_init+0x1c8>)
200210b6:	f3c3 7380 	ubfx	r3, r3, #30, #1
200210ba:	f083 0301 	eor.w	r3, r3, #1
200210be:	2100      	movs	r1, #0
200210c0:	2002      	movs	r0, #2
200210c2:	7013      	strb	r3, [r2, #0]
200210c4:	f7ff ff46 	bl	20020f54 <sd1_send_cmd>
200210c8:	2801      	cmp	r0, #1
200210ca:	f000 8081 	beq.w	200211d0 <sdio_emmc_init+0x184>
200210ce:	2802      	cmp	r0, #2
200210d0:	d07e      	beq.n	200211d0 <sdio_emmc_init+0x184>
200210d2:	ab08      	add	r3, sp, #32
200210d4:	9300      	str	r3, [sp, #0]
200210d6:	aa0a      	add	r2, sp, #40	@ 0x28
200210d8:	ab09      	add	r3, sp, #36	@ 0x24
200210da:	a90b      	add	r1, sp, #44	@ 0x2c
200210dc:	f10d 000f 	add.w	r0, sp, #15
200210e0:	f7ff ff80 	bl	20020fe4 <sd1_get_rsp>
200210e4:	f44f 3180 	mov.w	r1, #65536	@ 0x10000
200210e8:	2003      	movs	r0, #3
200210ea:	f7ff ff33 	bl	20020f54 <sd1_send_cmd>
200210ee:	2801      	cmp	r0, #1
200210f0:	d070      	beq.n	200211d4 <sdio_emmc_init+0x188>
200210f2:	2802      	cmp	r0, #2
200210f4:	d070      	beq.n	200211d8 <sdio_emmc_init+0x18c>
200210f6:	ab06      	add	r3, sp, #24
200210f8:	9500      	str	r5, [sp, #0]
200210fa:	aa05      	add	r2, sp, #20
200210fc:	a904      	add	r1, sp, #16
200210fe:	f10d 000f 	add.w	r0, sp, #15
20021102:	f7ff ff6f 	bl	20020fe4 <sd1_get_rsp>
20021106:	f89d 300f 	ldrb.w	r3, [sp, #15]
2002110a:	2b03      	cmp	r3, #3
2002110c:	d166      	bne.n	200211dc <sdio_emmc_init+0x190>
2002110e:	4c3e      	ldr	r4, [pc, #248]	@ (20021208 <sdio_emmc_init+0x1bc>)
20021110:	f44f 3180 	mov.w	r1, #65536	@ 0x10000
20021114:	6be3      	ldr	r3, [r4, #60]	@ 0x3c
20021116:	2009      	movs	r0, #9
20021118:	f023 0320 	bic.w	r3, r3, #32
2002111c:	63e3      	str	r3, [r4, #60]	@ 0x3c
2002111e:	f7ff ff19 	bl	20020f54 <sd1_send_cmd>
20021122:	2801      	cmp	r0, #1
20021124:	d05c      	beq.n	200211e0 <sdio_emmc_init+0x194>
20021126:	2802      	cmp	r0, #2
20021128:	d05c      	beq.n	200211e4 <sdio_emmc_init+0x198>
2002112a:	ab06      	add	r3, sp, #24
2002112c:	aa05      	add	r2, sp, #20
2002112e:	a904      	add	r1, sp, #16
20021130:	f10d 000f 	add.w	r0, sp, #15
20021134:	9500      	str	r5, [sp, #0]
20021136:	f7ff ff55 	bl	20020fe4 <sd1_get_rsp>
2002113a:	f44f 53b8 	mov.w	r3, #5888	@ 0x1700
2002113e:	6323      	str	r3, [r4, #48]	@ 0x30
20021140:	6b23      	ldr	r3, [r4, #48]	@ 0x30
20021142:	f44f 3180 	mov.w	r1, #65536	@ 0x10000
20021146:	f043 0302 	orr.w	r3, r3, #2
2002114a:	6323      	str	r3, [r4, #48]	@ 0x30
2002114c:	f04f 7300 	mov.w	r3, #33554432	@ 0x2000000
20021150:	6223      	str	r3, [r4, #32]
20021152:	2300      	movs	r3, #0
20021154:	2007      	movs	r0, #7
20021156:	63e3      	str	r3, [r4, #60]	@ 0x3c
20021158:	f7ff fefc 	bl	20020f54 <sd1_send_cmd>
2002115c:	2801      	cmp	r0, #1
2002115e:	d043      	beq.n	200211e8 <sdio_emmc_init+0x19c>
20021160:	2802      	cmp	r0, #2
20021162:	d043      	beq.n	200211ec <sdio_emmc_init+0x1a0>
20021164:	ab06      	add	r3, sp, #24
20021166:	9500      	str	r5, [sp, #0]
20021168:	aa05      	add	r2, sp, #20
2002116a:	a904      	add	r1, sp, #16
2002116c:	f10d 000f 	add.w	r0, sp, #15
20021170:	f7ff ff38 	bl	20020fe4 <sd1_get_rsp>
20021174:	f89d 300f 	ldrb.w	r3, [sp, #15]
20021178:	2b07      	cmp	r3, #7
2002117a:	d139      	bne.n	200211f0 <sdio_emmc_init+0x1a4>
2002117c:	2101      	movs	r1, #1
2002117e:	2000      	movs	r0, #0
20021180:	f7ff ff40 	bl	20021004 <sd1_read>
20021184:	f04f 33ff 	mov.w	r3, #4294967295
20021188:	2100      	movs	r1, #0
2002118a:	2011      	movs	r0, #17
2002118c:	6023      	str	r3, [r4, #0]
2002118e:	f7ff fee1 	bl	20020f54 <sd1_send_cmd>
20021192:	2801      	cmp	r0, #1
20021194:	d02e      	beq.n	200211f4 <sdio_emmc_init+0x1a8>
20021196:	2802      	cmp	r0, #2
20021198:	d02e      	beq.n	200211f8 <sdio_emmc_init+0x1ac>
2002119a:	ab06      	add	r3, sp, #24
2002119c:	9500      	str	r5, [sp, #0]
2002119e:	aa05      	add	r2, sp, #20
200211a0:	a904      	add	r1, sp, #16
200211a2:	f10d 000f 	add.w	r0, sp, #15
200211a6:	f7ff ff1d 	bl	20020fe4 <sd1_get_rsp>
200211aa:	f89d 300f 	ldrb.w	r3, [sp, #15]
200211ae:	2b11      	cmp	r3, #17
200211b0:	d124      	bne.n	200211fc <sdio_emmc_init+0x1b0>
200211b2:	2320      	movs	r3, #32
200211b4:	62e3      	str	r3, [r4, #44]	@ 0x2c
200211b6:	f7ff ff35 	bl	20021024 <sd1_wait_read>
200211ba:	6823      	ldr	r3, [r4, #0]
200211bc:	061a      	lsls	r2, r3, #24
200211be:	d41f      	bmi.n	20021200 <sdio_emmc_init+0x1b4>
200211c0:	6823      	ldr	r3, [r4, #0]
200211c2:	065b      	lsls	r3, r3, #25
200211c4:	d41e      	bmi.n	20021204 <sdio_emmc_init+0x1b8>
200211c6:	2080      	movs	r0, #128	@ 0x80
200211c8:	3801      	subs	r0, #1
200211ca:	f8d4 3200 	ldr.w	r3, [r4, #512]	@ 0x200
200211ce:	d1fb      	bne.n	200211c8 <sdio_emmc_init+0x17c>
200211d0:	b00d      	add	sp, #52	@ 0x34
200211d2:	bd30      	pop	{r4, r5, pc}
200211d4:	2003      	movs	r0, #3
200211d6:	e7fb      	b.n	200211d0 <sdio_emmc_init+0x184>
200211d8:	2004      	movs	r0, #4
200211da:	e7f9      	b.n	200211d0 <sdio_emmc_init+0x184>
200211dc:	2005      	movs	r0, #5
200211de:	e7f7      	b.n	200211d0 <sdio_emmc_init+0x184>
200211e0:	2006      	movs	r0, #6
200211e2:	e7f5      	b.n	200211d0 <sdio_emmc_init+0x184>
200211e4:	2007      	movs	r0, #7
200211e6:	e7f3      	b.n	200211d0 <sdio_emmc_init+0x184>
200211e8:	2008      	movs	r0, #8
200211ea:	e7f1      	b.n	200211d0 <sdio_emmc_init+0x184>
200211ec:	2009      	movs	r0, #9
200211ee:	e7ef      	b.n	200211d0 <sdio_emmc_init+0x184>
200211f0:	200a      	movs	r0, #10
200211f2:	e7ed      	b.n	200211d0 <sdio_emmc_init+0x184>
200211f4:	2012      	movs	r0, #18
200211f6:	e7eb      	b.n	200211d0 <sdio_emmc_init+0x184>
200211f8:	2013      	movs	r0, #19
200211fa:	e7e9      	b.n	200211d0 <sdio_emmc_init+0x184>
200211fc:	2014      	movs	r0, #20
200211fe:	e7e7      	b.n	200211d0 <sdio_emmc_init+0x184>
20021200:	2015      	movs	r0, #21
20021202:	e7e5      	b.n	200211d0 <sdio_emmc_init+0x184>
20021204:	2016      	movs	r0, #22
20021206:	e7e3      	b.n	200211d0 <sdio_emmc_init+0x184>
20021208:	50045000 	.word	0x50045000
2002120c:	00016700 	.word	0x00016700
20021210:	40000080 	.word	0x40000080
20021214:	20042c0c 	.word	0x20042c0c

20021218 <emmc_read_data>:
20021218:	b570      	push	{r4, r5, r6, lr}
2002121a:	4606      	mov	r6, r0
2002121c:	460d      	mov	r5, r1
2002121e:	2000      	movs	r0, #0
20021220:	2101      	movs	r1, #1
20021222:	b088      	sub	sp, #32
20021224:	4614      	mov	r4, r2
20021226:	f7ff feed 	bl	20021004 <sd1_read>
2002122a:	f04f 32ff 	mov.w	r2, #4294967295
2002122e:	4b1c      	ldr	r3, [pc, #112]	@ (200212a0 <emmc_read_data+0x88>)
20021230:	601a      	str	r2, [r3, #0]
20021232:	4b1c      	ldr	r3, [pc, #112]	@ (200212a4 <emmc_read_data+0x8c>)
20021234:	781b      	ldrb	r3, [r3, #0]
20021236:	b903      	cbnz	r3, 2002123a <emmc_read_data+0x22>
20021238:	0a76      	lsrs	r6, r6, #9
2002123a:	4631      	mov	r1, r6
2002123c:	2011      	movs	r0, #17
2002123e:	f7ff fe89 	bl	20020f54 <sd1_send_cmd>
20021242:	3801      	subs	r0, #1
20021244:	b2c0      	uxtb	r0, r0
20021246:	2801      	cmp	r0, #1
20021248:	d802      	bhi.n	20021250 <emmc_read_data+0x38>
2002124a:	2000      	movs	r0, #0
2002124c:	b008      	add	sp, #32
2002124e:	bd70      	pop	{r4, r5, r6, pc}
20021250:	ab07      	add	r3, sp, #28
20021252:	9300      	str	r3, [sp, #0]
20021254:	aa05      	add	r2, sp, #20
20021256:	ab06      	add	r3, sp, #24
20021258:	a904      	add	r1, sp, #16
2002125a:	f10d 000f 	add.w	r0, sp, #15
2002125e:	f7ff fec1 	bl	20020fe4 <sd1_get_rsp>
20021262:	f89d 300f 	ldrb.w	r3, [sp, #15]
20021266:	2b11      	cmp	r3, #17
20021268:	d1ef      	bne.n	2002124a <emmc_read_data+0x32>
2002126a:	f04f 33ff 	mov.w	r3, #4294967295
2002126e:	4e0c      	ldr	r6, [pc, #48]	@ (200212a0 <emmc_read_data+0x88>)
20021270:	6033      	str	r3, [r6, #0]
20021272:	2320      	movs	r3, #32
20021274:	62f3      	str	r3, [r6, #44]	@ 0x2c
20021276:	f7ff fed5 	bl	20021024 <sd1_wait_read>
2002127a:	6833      	ldr	r3, [r6, #0]
2002127c:	061a      	lsls	r2, r3, #24
2002127e:	d4e4      	bmi.n	2002124a <emmc_read_data+0x32>
20021280:	6833      	ldr	r3, [r6, #0]
20021282:	065b      	lsls	r3, r3, #25
20021284:	d4e1      	bmi.n	2002124a <emmc_read_data+0x32>
20021286:	f024 0303 	bic.w	r3, r4, #3
2002128a:	442b      	add	r3, r5
2002128c:	429d      	cmp	r5, r3
2002128e:	d101      	bne.n	20021294 <emmc_read_data+0x7c>
20021290:	4620      	mov	r0, r4
20021292:	e7db      	b.n	2002124c <emmc_read_data+0x34>
20021294:	f8d6 2200 	ldr.w	r2, [r6, #512]	@ 0x200
20021298:	f845 2b04 	str.w	r2, [r5], #4
2002129c:	e7f6      	b.n	2002128c <emmc_read_data+0x74>
2002129e:	bf00      	nop
200212a0:	50045000 	.word	0x50045000
200212a4:	20042c0c 	.word	0x20042c0c

200212a8 <sdio_sd_init>:
200212a8:	b5f0      	push	{r4, r5, r6, r7, lr}
200212aa:	b08d      	sub	sp, #52	@ 0x34
200212ac:	f7ff fe26 	bl	20020efc <sd1_init>
200212b0:	4c83      	ldr	r4, [pc, #524]	@ (200214c0 <sdio_sd_init+0x218>)
200212b2:	4b84      	ldr	r3, [pc, #528]	@ (200214c4 <sdio_sd_init+0x21c>)
200212b4:	2500      	movs	r5, #0
200212b6:	6323      	str	r3, [r4, #48]	@ 0x30
200212b8:	6b23      	ldr	r3, [r4, #48]	@ 0x30
200212ba:	f44f 70fa 	mov.w	r0, #500	@ 0x1f4
200212be:	f043 0302 	orr.w	r3, r3, #2
200212c2:	6323      	str	r3, [r4, #48]	@ 0x30
200212c4:	f44f 2300 	mov.w	r3, #524288	@ 0x80000
200212c8:	62e5      	str	r5, [r4, #44]	@ 0x2c
200212ca:	6223      	str	r3, [r4, #32]
200212cc:	f000 fbdd 	bl	20021a8a <HAL_Delay_us>
200212d0:	4629      	mov	r1, r5
200212d2:	4628      	mov	r0, r5
200212d4:	f7ff fe3e 	bl	20020f54 <sd1_send_cmd>
200212d8:	2301      	movs	r3, #1
200212da:	65e3      	str	r3, [r4, #92]	@ 0x5c
200212dc:	6de3      	ldr	r3, [r4, #92]	@ 0x5c
200212de:	079a      	lsls	r2, r3, #30
200212e0:	d5fc      	bpl.n	200212dc <sdio_sd_init+0x34>
200212e2:	f44f 71d5 	mov.w	r1, #426	@ 0x1aa
200212e6:	2008      	movs	r0, #8
200212e8:	f7ff fe34 	bl	20020f54 <sd1_send_cmd>
200212ec:	3801      	subs	r0, #1
200212ee:	b2c0      	uxtb	r0, r0
200212f0:	2801      	cmp	r0, #1
200212f2:	d802      	bhi.n	200212fa <sdio_sd_init+0x52>
200212f4:	2038      	movs	r0, #56	@ 0x38
200212f6:	b00d      	add	sp, #52	@ 0x34
200212f8:	bdf0      	pop	{r4, r5, r6, r7, pc}
200212fa:	ac07      	add	r4, sp, #28
200212fc:	ab06      	add	r3, sp, #24
200212fe:	9400      	str	r4, [sp, #0]
20021300:	aa05      	add	r2, sp, #20
20021302:	a904      	add	r1, sp, #16
20021304:	f10d 000f 	add.w	r0, sp, #15
20021308:	f7ff fe6c 	bl	20020fe4 <sd1_get_rsp>
2002130c:	f89d 300f 	ldrb.w	r3, [sp, #15]
20021310:	2b08      	cmp	r3, #8
20021312:	d1ef      	bne.n	200212f4 <sdio_sd_init+0x4c>
20021314:	9b04      	ldr	r3, [sp, #16]
20021316:	f5b3 7fd5 	cmp.w	r3, #426	@ 0x1aa
2002131a:	d1eb      	bne.n	200212f4 <sdio_sd_init+0x4c>
2002131c:	2200      	movs	r2, #0
2002131e:	2029      	movs	r0, #41	@ 0x29
20021320:	4969      	ldr	r1, [pc, #420]	@ (200214c8 <sdio_sd_init+0x220>)
20021322:	f7ff fe41 	bl	20020fa8 <sd1_send_acmd>
20021326:	2801      	cmp	r0, #1
20021328:	f000 80bd 	beq.w	200214a6 <sdio_sd_init+0x1fe>
2002132c:	ab06      	add	r3, sp, #24
2002132e:	9400      	str	r4, [sp, #0]
20021330:	aa05      	add	r2, sp, #20
20021332:	a904      	add	r1, sp, #16
20021334:	f10d 000f 	add.w	r0, sp, #15
20021338:	f7ff fe54 	bl	20020fe4 <sd1_get_rsp>
2002133c:	9b04      	ldr	r3, [sp, #16]
2002133e:	2b00      	cmp	r3, #0
20021340:	db03      	blt.n	2002134a <sdio_sd_init+0xa2>
20021342:	2002      	movs	r0, #2
20021344:	f000 fba1 	bl	20021a8a <HAL_Delay_us>
20021348:	e7e8      	b.n	2002131c <sdio_sd_init+0x74>
2002134a:	2100      	movs	r1, #0
2002134c:	2002      	movs	r0, #2
2002134e:	f7ff fe01 	bl	20020f54 <sd1_send_cmd>
20021352:	3801      	subs	r0, #1
20021354:	b2c0      	uxtb	r0, r0
20021356:	2801      	cmp	r0, #1
20021358:	f240 80a7 	bls.w	200214aa <sdio_sd_init+0x202>
2002135c:	ab08      	add	r3, sp, #32
2002135e:	9300      	str	r3, [sp, #0]
20021360:	aa0a      	add	r2, sp, #40	@ 0x28
20021362:	ab09      	add	r3, sp, #36	@ 0x24
20021364:	a90b      	add	r1, sp, #44	@ 0x2c
20021366:	f10d 000f 	add.w	r0, sp, #15
2002136a:	f7ff fe3b 	bl	20020fe4 <sd1_get_rsp>
2002136e:	2100      	movs	r1, #0
20021370:	2003      	movs	r0, #3
20021372:	f7ff fdef 	bl	20020f54 <sd1_send_cmd>
20021376:	3801      	subs	r0, #1
20021378:	b2c0      	uxtb	r0, r0
2002137a:	2801      	cmp	r0, #1
2002137c:	d801      	bhi.n	20021382 <sdio_sd_init+0xda>
2002137e:	2033      	movs	r0, #51	@ 0x33
20021380:	e7b9      	b.n	200212f6 <sdio_sd_init+0x4e>
20021382:	ab06      	add	r3, sp, #24
20021384:	9400      	str	r4, [sp, #0]
20021386:	aa05      	add	r2, sp, #20
20021388:	a904      	add	r1, sp, #16
2002138a:	f10d 000f 	add.w	r0, sp, #15
2002138e:	f7ff fe29 	bl	20020fe4 <sd1_get_rsp>
20021392:	f89d 300f 	ldrb.w	r3, [sp, #15]
20021396:	2b03      	cmp	r3, #3
20021398:	d1f1      	bne.n	2002137e <sdio_sd_init+0xd6>
2002139a:	9f04      	ldr	r7, [sp, #16]
2002139c:	2009      	movs	r0, #9
2002139e:	0c3d      	lsrs	r5, r7, #16
200213a0:	042d      	lsls	r5, r5, #16
200213a2:	4629      	mov	r1, r5
200213a4:	f7ff fdd6 	bl	20020f54 <sd1_send_cmd>
200213a8:	3801      	subs	r0, #1
200213aa:	b2c0      	uxtb	r0, r0
200213ac:	2801      	cmp	r0, #1
200213ae:	d97e      	bls.n	200214ae <sdio_sd_init+0x206>
200213b0:	9400      	str	r4, [sp, #0]
200213b2:	ab06      	add	r3, sp, #24
200213b4:	aa05      	add	r2, sp, #20
200213b6:	a904      	add	r1, sp, #16
200213b8:	f10d 000f 	add.w	r0, sp, #15
200213bc:	f7ff fe12 	bl	20020fe4 <sd1_get_rsp>
200213c0:	e9dd 2004 	ldrd	r2, r0, [sp, #16]
200213c4:	9c06      	ldr	r4, [sp, #24]
200213c6:	9907      	ldr	r1, [sp, #28]
200213c8:	0e23      	lsrs	r3, r4, #24
200213ca:	ea43 2301 	orr.w	r3, r3, r1, lsl #8
200213ce:	0e01      	lsrs	r1, r0, #24
200213d0:	ea41 2104 	orr.w	r1, r1, r4, lsl #8
200213d4:	9105      	str	r1, [sp, #20]
200213d6:	0e11      	lsrs	r1, r2, #24
200213d8:	9304      	str	r3, [sp, #16]
200213da:	ea41 2100 	orr.w	r1, r1, r0, lsl #8
200213de:	0212      	lsls	r2, r2, #8
200213e0:	0f9b      	lsrs	r3, r3, #30
200213e2:	9106      	str	r1, [sp, #24]
200213e4:	9207      	str	r2, [sp, #28]
200213e6:	d01b      	beq.n	20021420 <sdio_sd_init+0x178>
200213e8:	2b01      	cmp	r3, #1
200213ea:	d162      	bne.n	200214b2 <sdio_sd_init+0x20a>
200213ec:	2300      	movs	r3, #0
200213ee:	4a37      	ldr	r2, [pc, #220]	@ (200214cc <sdio_sd_init+0x224>)
200213f0:	4c33      	ldr	r4, [pc, #204]	@ (200214c0 <sdio_sd_init+0x218>)
200213f2:	7013      	strb	r3, [r2, #0]
200213f4:	f44f 63a0 	mov.w	r3, #1280	@ 0x500
200213f8:	6323      	str	r3, [r4, #48]	@ 0x30
200213fa:	6b23      	ldr	r3, [r4, #48]	@ 0x30
200213fc:	2600      	movs	r6, #0
200213fe:	f043 0302 	orr.w	r3, r3, #2
20021402:	6323      	str	r3, [r4, #48]	@ 0x30
20021404:	f04f 7300 	mov.w	r3, #33554432	@ 0x2000000
20021408:	4629      	mov	r1, r5
2002140a:	6223      	str	r3, [r4, #32]
2002140c:	2007      	movs	r0, #7
2002140e:	63e6      	str	r6, [r4, #60]	@ 0x3c
20021410:	f7ff fda0 	bl	20020f54 <sd1_send_cmd>
20021414:	3801      	subs	r0, #1
20021416:	b2c0      	uxtb	r0, r0
20021418:	2801      	cmp	r0, #1
2002141a:	d803      	bhi.n	20021424 <sdio_sd_init+0x17c>
2002141c:	2037      	movs	r0, #55	@ 0x37
2002141e:	e76a      	b.n	200212f6 <sdio_sd_init+0x4e>
20021420:	2301      	movs	r3, #1
20021422:	e7e4      	b.n	200213ee <sdio_sd_init+0x146>
20021424:	ad07      	add	r5, sp, #28
20021426:	ab06      	add	r3, sp, #24
20021428:	9500      	str	r5, [sp, #0]
2002142a:	aa05      	add	r2, sp, #20
2002142c:	a904      	add	r1, sp, #16
2002142e:	f10d 000f 	add.w	r0, sp, #15
20021432:	f7ff fdd7 	bl	20020fe4 <sd1_get_rsp>
20021436:	f89d 300f 	ldrb.w	r3, [sp, #15]
2002143a:	2b07      	cmp	r3, #7
2002143c:	d1ee      	bne.n	2002141c <sdio_sd_init+0x174>
2002143e:	4631      	mov	r1, r6
20021440:	2006      	movs	r0, #6
20021442:	0c3a      	lsrs	r2, r7, #16
20021444:	f7ff fdb0 	bl	20020fa8 <sd1_send_acmd>
20021448:	3801      	subs	r0, #1
2002144a:	b2c0      	uxtb	r0, r0
2002144c:	2801      	cmp	r0, #1
2002144e:	d932      	bls.n	200214b6 <sdio_sd_init+0x20e>
20021450:	2101      	movs	r1, #1
20021452:	4630      	mov	r0, r6
20021454:	f7ff fdd6 	bl	20021004 <sd1_read>
20021458:	4631      	mov	r1, r6
2002145a:	2011      	movs	r0, #17
2002145c:	f7ff fd7a 	bl	20020f54 <sd1_send_cmd>
20021460:	3801      	subs	r0, #1
20021462:	b2c0      	uxtb	r0, r0
20021464:	2801      	cmp	r0, #1
20021466:	d801      	bhi.n	2002146c <sdio_sd_init+0x1c4>
20021468:	2052      	movs	r0, #82	@ 0x52
2002146a:	e744      	b.n	200212f6 <sdio_sd_init+0x4e>
2002146c:	ab06      	add	r3, sp, #24
2002146e:	9500      	str	r5, [sp, #0]
20021470:	aa05      	add	r2, sp, #20
20021472:	a904      	add	r1, sp, #16
20021474:	f10d 000f 	add.w	r0, sp, #15
20021478:	f7ff fdb4 	bl	20020fe4 <sd1_get_rsp>
2002147c:	f89d 300f 	ldrb.w	r3, [sp, #15]
20021480:	2b11      	cmp	r3, #17
20021482:	d1f1      	bne.n	20021468 <sdio_sd_init+0x1c0>
20021484:	f04f 33ff 	mov.w	r3, #4294967295
20021488:	6023      	str	r3, [r4, #0]
2002148a:	2320      	movs	r3, #32
2002148c:	62e3      	str	r3, [r4, #44]	@ 0x2c
2002148e:	f7ff fdc9 	bl	20021024 <sd1_wait_read>
20021492:	6823      	ldr	r3, [r4, #0]
20021494:	061b      	lsls	r3, r3, #24
20021496:	d410      	bmi.n	200214ba <sdio_sd_init+0x212>
20021498:	6823      	ldr	r3, [r4, #0]
2002149a:	f013 0f40 	tst.w	r3, #64	@ 0x40
2002149e:	bf14      	ite	ne
200214a0:	2044      	movne	r0, #68	@ 0x44
200214a2:	2001      	moveq	r0, #1
200214a4:	e727      	b.n	200212f6 <sdio_sd_init+0x4e>
200214a6:	2034      	movs	r0, #52	@ 0x34
200214a8:	e725      	b.n	200212f6 <sdio_sd_init+0x4e>
200214aa:	2032      	movs	r0, #50	@ 0x32
200214ac:	e723      	b.n	200212f6 <sdio_sd_init+0x4e>
200214ae:	2039      	movs	r0, #57	@ 0x39
200214b0:	e721      	b.n	200212f6 <sdio_sd_init+0x4e>
200214b2:	2054      	movs	r0, #84	@ 0x54
200214b4:	e71f      	b.n	200212f6 <sdio_sd_init+0x4e>
200214b6:	2036      	movs	r0, #54	@ 0x36
200214b8:	e71d      	b.n	200212f6 <sdio_sd_init+0x4e>
200214ba:	204f      	movs	r0, #79	@ 0x4f
200214bc:	e71b      	b.n	200212f6 <sdio_sd_init+0x4e>
200214be:	bf00      	nop
200214c0:	50045000 	.word	0x50045000
200214c4:	00016700 	.word	0x00016700
200214c8:	40ff8000 	.word	0x40ff8000
200214cc:	20042c0d 	.word	0x20042c0d

200214d0 <sd_read_data>:
200214d0:	b570      	push	{r4, r5, r6, lr}
200214d2:	4606      	mov	r6, r0
200214d4:	460d      	mov	r5, r1
200214d6:	2000      	movs	r0, #0
200214d8:	2101      	movs	r1, #1
200214da:	b088      	sub	sp, #32
200214dc:	4614      	mov	r4, r2
200214de:	f7ff fd91 	bl	20021004 <sd1_read>
200214e2:	4b1b      	ldr	r3, [pc, #108]	@ (20021550 <sd_read_data+0x80>)
200214e4:	781b      	ldrb	r3, [r3, #0]
200214e6:	b903      	cbnz	r3, 200214ea <sd_read_data+0x1a>
200214e8:	0a76      	lsrs	r6, r6, #9
200214ea:	4631      	mov	r1, r6
200214ec:	2011      	movs	r0, #17
200214ee:	f7ff fd31 	bl	20020f54 <sd1_send_cmd>
200214f2:	3801      	subs	r0, #1
200214f4:	b2c0      	uxtb	r0, r0
200214f6:	2801      	cmp	r0, #1
200214f8:	d802      	bhi.n	20021500 <sd_read_data+0x30>
200214fa:	2000      	movs	r0, #0
200214fc:	b008      	add	sp, #32
200214fe:	bd70      	pop	{r4, r5, r6, pc}
20021500:	ab07      	add	r3, sp, #28
20021502:	9300      	str	r3, [sp, #0]
20021504:	aa05      	add	r2, sp, #20
20021506:	ab06      	add	r3, sp, #24
20021508:	a904      	add	r1, sp, #16
2002150a:	f10d 000f 	add.w	r0, sp, #15
2002150e:	f7ff fd69 	bl	20020fe4 <sd1_get_rsp>
20021512:	f89d 300f 	ldrb.w	r3, [sp, #15]
20021516:	2b11      	cmp	r3, #17
20021518:	d1ef      	bne.n	200214fa <sd_read_data+0x2a>
2002151a:	f04f 33ff 	mov.w	r3, #4294967295
2002151e:	4e0d      	ldr	r6, [pc, #52]	@ (20021554 <sd_read_data+0x84>)
20021520:	6033      	str	r3, [r6, #0]
20021522:	2320      	movs	r3, #32
20021524:	62f3      	str	r3, [r6, #44]	@ 0x2c
20021526:	f7ff fd7d 	bl	20021024 <sd1_wait_read>
2002152a:	6833      	ldr	r3, [r6, #0]
2002152c:	061a      	lsls	r2, r3, #24
2002152e:	d4e4      	bmi.n	200214fa <sd_read_data+0x2a>
20021530:	6833      	ldr	r3, [r6, #0]
20021532:	065b      	lsls	r3, r3, #25
20021534:	d4e1      	bmi.n	200214fa <sd_read_data+0x2a>
20021536:	f024 0303 	bic.w	r3, r4, #3
2002153a:	442b      	add	r3, r5
2002153c:	429d      	cmp	r5, r3
2002153e:	d101      	bne.n	20021544 <sd_read_data+0x74>
20021540:	4620      	mov	r0, r4
20021542:	e7db      	b.n	200214fc <sd_read_data+0x2c>
20021544:	f8d6 2200 	ldr.w	r2, [r6, #512]	@ 0x200
20021548:	f845 2b04 	str.w	r2, [r5], #4
2002154c:	e7f6      	b.n	2002153c <sd_read_data+0x6c>
2002154e:	bf00      	nop
20021550:	20042c0d 	.word	0x20042c0d
20021554:	50045000 	.word	0x50045000

20021558 <is_addr_in_nor>:
20021558:	4b09      	ldr	r3, [pc, #36]	@ (20021580 <is_addr_in_nor+0x28>)
2002155a:	4602      	mov	r2, r0
2002155c:	681b      	ldr	r3, [r3, #0]
2002155e:	b163      	cbz	r3, 2002157a <is_addr_in_nor+0x22>
20021560:	f893 002b 	ldrb.w	r0, [r3, #43]	@ 0x2b
20021564:	b948      	cbnz	r0, 2002157a <is_addr_in_nor+0x22>
20021566:	6919      	ldr	r1, [r3, #16]
20021568:	4291      	cmp	r1, r2
2002156a:	d807      	bhi.n	2002157c <is_addr_in_nor+0x24>
2002156c:	695b      	ldr	r3, [r3, #20]
2002156e:	4419      	add	r1, r3
20021570:	4291      	cmp	r1, r2
20021572:	bf94      	ite	ls
20021574:	2000      	movls	r0, #0
20021576:	2001      	movhi	r0, #1
20021578:	4770      	bx	lr
2002157a:	2000      	movs	r0, #0
2002157c:	4770      	bx	lr
2002157e:	bf00      	nop
20021580:	20046d30 	.word	0x20046d30

20021584 <sifli_verify_img_cmac_hash>:
20021584:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
20021588:	461d      	mov	r5, r3
2002158a:	4b16      	ldr	r3, [pc, #88]	@ (200215e4 <sifli_verify_img_cmac_hash+0x60>)
2002158c:	460e      	mov	r6, r1
2002158e:	681b      	ldr	r3, [r3, #0]
20021590:	4617      	mov	r7, r2
20021592:	b092      	sub	sp, #72	@ 0x48
20021594:	b12b      	cbz	r3, 200215a2 <sifli_verify_img_cmac_hash+0x1e>
20021596:	b920      	cbnz	r0, 200215a2 <sifli_verify_img_cmac_hash+0x1e>
20021598:	2220      	movs	r2, #32
2002159a:	2002      	movs	r0, #2
2002159c:	4912      	ldr	r1, [pc, #72]	@ (200215e8 <sifli_verify_img_cmac_hash+0x64>)
2002159e:	4798      	blx	r3
200215a0:	4811      	ldr	r0, [pc, #68]	@ (200215e8 <sifli_verify_img_cmac_hash+0x64>)
200215a2:	4601      	mov	r1, r0
200215a4:	2220      	movs	r2, #32
200215a6:	a803      	add	r0, sp, #12
200215a8:	f004 fa5e 	bl	20025a68 <sf_crypto_aes_cmac_init>
200215ac:	4604      	mov	r4, r0
200215ae:	b100      	cbz	r0, 200215b2 <sifli_verify_img_cmac_hash+0x2e>
200215b0:	e7fe      	b.n	200215b0 <sifli_verify_img_cmac_hash+0x2c>
200215b2:	f8df 8038 	ldr.w	r8, [pc, #56]	@ 200215ec <sifli_verify_img_cmac_hash+0x68>
200215b6:	2301      	movs	r3, #1
200215b8:	463a      	mov	r2, r7
200215ba:	4631      	mov	r1, r6
200215bc:	f8cd 8000 	str.w	r8, [sp]
200215c0:	a803      	add	r0, sp, #12
200215c2:	f004 fa8e 	bl	20025ae2 <sf_crypto_aes_cmac_calc>
200215c6:	b950      	cbnz	r0, 200215de <sifli_verify_img_cmac_hash+0x5a>
200215c8:	2210      	movs	r2, #16
200215ca:	4629      	mov	r1, r5
200215cc:	4640      	mov	r0, r8
200215ce:	f004 feb1 	bl	20026334 <memcmp>
200215d2:	fab0 f080 	clz	r0, r0
200215d6:	0940      	lsrs	r0, r0, #5
200215d8:	b012      	add	sp, #72	@ 0x48
200215da:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
200215de:	4620      	mov	r0, r4
200215e0:	e7fa      	b.n	200215d8 <sifli_verify_img_cmac_hash+0x54>
200215e2:	bf00      	nop
200215e4:	20047134 	.word	0x20047134
200215e8:	2004c960 	.word	0x2004c960
200215ec:	2004c980 	.word	0x2004c980

200215f0 <sboot_init>:
200215f0:	b507      	push	{r0, r1, r2, lr}
200215f2:	f7ff fb55 	bl	20020ca0 <sifli_hw_efuse_load_bank0>
200215f6:	b150      	cbz	r0, 2002160e <sboot_init+0x1e>
200215f8:	2302      	movs	r3, #2
200215fa:	21ee      	movs	r1, #238	@ 0xee
200215fc:	f10d 0207 	add.w	r2, sp, #7
20021600:	f006 fdd6 	bl	200281b0 <HAL_EFUSE_Extract>
20021604:	2800      	cmp	r0, #0
20021606:	dc08      	bgt.n	2002161a <sboot_init+0x2a>
20021608:	b003      	add	sp, #12
2002160a:	f85d fb04 	ldr.w	pc, [sp], #4
2002160e:	4807      	ldr	r0, [pc, #28]	@ (2002162c <sboot_init+0x3c>)
20021610:	b003      	add	sp, #12
20021612:	f85d eb04 	ldr.w	lr, [sp], #4
20021616:	f004 bdaf 	b.w	20026178 <puts>
2002161a:	f89d 3007 	ldrb.w	r3, [sp, #7]
2002161e:	2b00      	cmp	r3, #0
20021620:	d0f2      	beq.n	20021608 <sboot_init+0x18>
20021622:	2201      	movs	r2, #1
20021624:	4b02      	ldr	r3, [pc, #8]	@ (20021630 <sboot_init+0x40>)
20021626:	701a      	strb	r2, [r3, #0]
20021628:	e7ee      	b.n	20021608 <sboot_init+0x18>
2002162a:	bf00      	nop
2002162c:	20026ceb 	.word	0x20026ceb
20021630:	2004c95c 	.word	0x2004c95c

20021634 <run_img>:
20021634:	f8d0 d000 	ldr.w	sp, [r0]
20021638:	f8d0 f004 	ldr.w	pc, [r0, #4]
2002163c:	4770      	bx	lr
	...

20021640 <dfu_boot_img_in_flash>:
20021640:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
20021644:	4e27      	ldr	r6, [pc, #156]	@ (200216e4 <dfu_boot_img_in_flash+0xa4>)
20021646:	1e84      	subs	r4, r0, #2
20021648:	eb06 1300 	add.w	r3, r6, r0, lsl #4
2002164c:	eb06 2040 	add.w	r0, r6, r0, lsl #9
20021650:	f8d0 7c00 	ldr.w	r7, [r0, #3072]	@ 0xc00
20021654:	f8d3 8004 	ldr.w	r8, [r3, #4]
20021658:	68dd      	ldr	r5, [r3, #12]
2002165a:	b177      	cbz	r7, 2002167a <dfu_boot_img_in_flash+0x3a>
2002165c:	45a8      	cmp	r8, r5
2002165e:	d00c      	beq.n	2002167a <dfu_boot_img_in_flash+0x3a>
20021660:	4628      	mov	r0, r5
20021662:	f7ff ff79 	bl	20021558 <is_addr_in_nor>
20021666:	b940      	cbnz	r0, 2002167a <dfu_boot_img_in_flash+0x3a>
20021668:	4b1f      	ldr	r3, [pc, #124]	@ (200216e8 <dfu_boot_img_in_flash+0xa8>)
2002166a:	4629      	mov	r1, r5
2002166c:	781a      	ldrb	r2, [r3, #0]
2002166e:	4b1f      	ldr	r3, [pc, #124]	@ (200216ec <dfu_boot_img_in_flash+0xac>)
20021670:	4640      	mov	r0, r8
20021672:	681b      	ldr	r3, [r3, #0]
20021674:	eb07 1202 	add.w	r2, r7, r2, lsl #4
20021678:	4798      	blx	r3
2002167a:	2c07      	cmp	r4, #7
2002167c:	dc30      	bgt.n	200216e0 <dfu_boot_img_in_flash+0xa0>
2002167e:	4263      	negs	r3, r4
20021680:	f003 0303 	and.w	r3, r3, #3
20021684:	f004 0703 	and.w	r7, r4, #3
20021688:	bf58      	it	pl
2002168a:	425f      	negpl	r7, r3
2002168c:	2f02      	cmp	r7, #2
2002168e:	d827      	bhi.n	200216e0 <dfu_boot_img_in_flash+0xa0>
20021690:	4628      	mov	r0, r5
20021692:	f7ff ff61 	bl	20021558 <is_addr_in_nor>
20021696:	b150      	cbz	r0, 200216ae <dfu_boot_img_in_flash+0x6e>
20021698:	4815      	ldr	r0, [pc, #84]	@ (200216f0 <dfu_boot_img_in_flash+0xb0>)
2002169a:	f104 0208 	add.w	r2, r4, #8
2002169e:	0252      	lsls	r2, r2, #9
200216a0:	4629      	mov	r1, r5
200216a2:	58b2      	ldr	r2, [r6, r2]
200216a4:	6800      	ldr	r0, [r0, #0]
200216a6:	eba8 0305 	sub.w	r3, r8, r5
200216aa:	f001 fd50 	bl	2002314e <HAL_FLASH_ALIAS_CFG>
200216ae:	4b0e      	ldr	r3, [pc, #56]	@ (200216e8 <dfu_boot_img_in_flash+0xa8>)
200216b0:	781b      	ldrb	r3, [r3, #0]
200216b2:	b923      	cbnz	r3, 200216be <dfu_boot_img_in_flash+0x7e>
200216b4:	4628      	mov	r0, r5
200216b6:	e8bd 41f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, lr}
200216ba:	f7ff bfbb 	b.w	20021634 <run_img>
200216be:	2f01      	cmp	r7, #1
200216c0:	d1f8      	bne.n	200216b4 <dfu_boot_img_in_flash+0x74>
200216c2:	3408      	adds	r4, #8
200216c4:	0264      	lsls	r4, r4, #9
200216c6:	5932      	ldr	r2, [r6, r4]
200216c8:	4629      	mov	r1, r5
200216ca:	2000      	movs	r0, #0
200216cc:	1953      	adds	r3, r2, r5
200216ce:	f7ff ff59 	bl	20021584 <sifli_verify_img_cmac_hash>
200216d2:	2800      	cmp	r0, #0
200216d4:	d1ee      	bne.n	200216b4 <dfu_boot_img_in_flash+0x74>
200216d6:	e8bd 41f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, lr}
200216da:	4806      	ldr	r0, [pc, #24]	@ (200216f4 <dfu_boot_img_in_flash+0xb4>)
200216dc:	f004 bd4c 	b.w	20026178 <puts>
200216e0:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
200216e4:	20047138 	.word	0x20047138
200216e8:	2004c95c 	.word	0x2004c95c
200216ec:	20046d3c 	.word	0x20046d3c
200216f0:	20046d30 	.word	0x20046d30
200216f4:	20026cfc 	.word	0x20026cfc

200216f8 <_close>:
200216f8:	f04f 30ff 	mov.w	r0, #4294967295
200216fc:	4770      	bx	lr

200216fe <_lseek>:
200216fe:	f04f 30ff 	mov.w	r0, #4294967295
20021702:	4770      	bx	lr

20021704 <_read>:
20021704:	2000      	movs	r0, #0
20021706:	4770      	bx	lr

20021708 <_fstat>:
20021708:	2000      	movs	r0, #0
2002170a:	4770      	bx	lr

2002170c <_isatty>:
2002170c:	2001      	movs	r0, #1
2002170e:	4770      	bx	lr

20021710 <flash_memset>:
20021710:	4603      	mov	r3, r0
20021712:	4402      	add	r2, r0
20021714:	4293      	cmp	r3, r2
20021716:	d100      	bne.n	2002171a <flash_memset+0xa>
20021718:	4770      	bx	lr
2002171a:	f803 1b01 	strb.w	r1, [r3], #1
2002171e:	e7f9      	b.n	20021714 <flash_memset+0x4>

20021720 <bsp_psramc_init>:
20021720:	b5f0      	push	{r4, r5, r6, r7, lr}
20021722:	b087      	sub	sp, #28
20021724:	f000 f850 	bl	200217c8 <BSP_GetFlash1DIV>
20021728:	f8ad 0000 	strh.w	r0, [sp]
2002172c:	f000 f852 	bl	200217d4 <BSP_GetFlash2DIV>
20021730:	2100      	movs	r1, #0
20021732:	f8ad 0002 	strh.w	r0, [sp, #2]
20021736:	2280      	movs	r2, #128	@ 0x80
20021738:	481f      	ldr	r0, [pc, #124]	@ (200217b8 <bsp_psramc_init+0x98>)
2002173a:	f7ff ffe9 	bl	20021710 <flash_memset>
2002173e:	460e      	mov	r6, r1
20021740:	4c1e      	ldr	r4, [pc, #120]	@ (200217bc <bsp_psramc_init+0x9c>)
20021742:	4f1d      	ldr	r7, [pc, #116]	@ (200217b8 <bsp_psramc_init+0x98>)
20021744:	7a25      	ldrb	r5, [r4, #8]
20021746:	b35d      	cbz	r5, 200217a0 <bsp_psramc_init+0x80>
20021748:	2214      	movs	r2, #20
2002174a:	2100      	movs	r1, #0
2002174c:	a801      	add	r0, sp, #4
2002174e:	f7ff ffdf 	bl	20021710 <flash_memset>
20021752:	6863      	ldr	r3, [r4, #4]
20021754:	4a1a      	ldr	r2, [pc, #104]	@ (200217c0 <bsp_psramc_init+0xa0>)
20021756:	9301      	str	r3, [sp, #4]
20021758:	4293      	cmp	r3, r2
2002175a:	d114      	bne.n	20021786 <bsp_psramc_init+0x66>
2002175c:	2001      	movs	r0, #1
2002175e:	f006 fa9b 	bl	20027c98 <bsp_psram_get_mpi_mode>
20021762:	b100      	cbz	r0, 20021766 <bsp_psramc_init+0x46>
20021764:	4605      	mov	r5, r0
20021766:	8963      	ldrh	r3, [r4, #10]
20021768:	9505      	str	r5, [sp, #20]
2002176a:	9304      	str	r3, [sp, #16]
2002176c:	68e3      	ldr	r3, [r4, #12]
2002176e:	9303      	str	r3, [sp, #12]
20021770:	f000 f8d1 	bl	20021916 <SystemPowerOnModeGet>
20021774:	1e43      	subs	r3, r0, #1
20021776:	4258      	negs	r0, r3
20021778:	4158      	adcs	r0, r3
2002177a:	f887 002f 	strb.w	r0, [r7, #47]	@ 0x2f
2002177e:	6923      	ldr	r3, [r4, #16]
20021780:	4798      	blx	r3
20021782:	b138      	cbz	r0, 20021794 <bsp_psramc_init+0x74>
20021784:	e7fe      	b.n	20021784 <bsp_psramc_init+0x64>
20021786:	4a0f      	ldr	r2, [pc, #60]	@ (200217c4 <bsp_psramc_init+0xa4>)
20021788:	4293      	cmp	r3, r2
2002178a:	d101      	bne.n	20021790 <bsp_psramc_init+0x70>
2002178c:	2002      	movs	r0, #2
2002178e:	e7e6      	b.n	2002175e <bsp_psramc_init+0x3e>
20021790:	4628      	mov	r0, r5
20021792:	e7e7      	b.n	20021764 <bsp_psramc_init+0x44>
20021794:	4638      	mov	r0, r7
20021796:	f83d 2016 	ldrh.w	r2, [sp, r6, lsl #1]
2002179a:	a901      	add	r1, sp, #4
2002179c:	f002 fe00 	bl	200243a0 <HAL_MPI_PSRAM_Init>
200217a0:	1c73      	adds	r3, r6, #1
200217a2:	2b02      	cmp	r3, #2
200217a4:	f04f 0601 	mov.w	r6, #1
200217a8:	f104 0414 	add.w	r4, r4, #20
200217ac:	f107 0740 	add.w	r7, r7, #64	@ 0x40
200217b0:	d1c8      	bne.n	20021744 <bsp_psramc_init+0x24>
200217b2:	2000      	movs	r0, #0
200217b4:	b007      	add	sp, #28
200217b6:	bdf0      	pop	{r4, r5, r6, r7, pc}
200217b8:	2004c994 	.word	0x2004c994
200217bc:	200271ec 	.word	0x200271ec
200217c0:	50041000 	.word	0x50041000
200217c4:	50042000 	.word	0x50042000

200217c8 <BSP_GetFlash1DIV>:
200217c8:	4b01      	ldr	r3, [pc, #4]	@ (200217d0 <BSP_GetFlash1DIV+0x8>)
200217ca:	8818      	ldrh	r0, [r3, #0]
200217cc:	4770      	bx	lr
200217ce:	bf00      	nop
200217d0:	20042c12 	.word	0x20042c12

200217d4 <BSP_GetFlash2DIV>:
200217d4:	4b01      	ldr	r3, [pc, #4]	@ (200217dc <BSP_GetFlash2DIV+0x8>)
200217d6:	8818      	ldrh	r0, [r3, #0]
200217d8:	4770      	bx	lr
200217da:	bf00      	nop
200217dc:	20042c10 	.word	0x20042c10

200217e0 <BSP_GetFlash3DIV>:
200217e0:	4b01      	ldr	r3, [pc, #4]	@ (200217e8 <BSP_GetFlash3DIV+0x8>)
200217e2:	8818      	ldrh	r0, [r3, #0]
200217e4:	4770      	bx	lr
200217e6:	bf00      	nop
200217e8:	20042c0e 	.word	0x20042c0e

200217ec <BSP_SetFlash1DIV>:
200217ec:	4b01      	ldr	r3, [pc, #4]	@ (200217f4 <BSP_SetFlash1DIV+0x8>)
200217ee:	8018      	strh	r0, [r3, #0]
200217f0:	4770      	bx	lr
200217f2:	bf00      	nop
200217f4:	20042c12 	.word	0x20042c12

200217f8 <BSP_SetFlash2DIV>:
200217f8:	4b01      	ldr	r3, [pc, #4]	@ (20021800 <BSP_SetFlash2DIV+0x8>)
200217fa:	8018      	strh	r0, [r3, #0]
200217fc:	4770      	bx	lr
200217fe:	bf00      	nop
20021800:	20042c10 	.word	0x20042c10

20021804 <BSP_SetFlash3DIV>:
20021804:	4b01      	ldr	r3, [pc, #4]	@ (2002180c <BSP_SetFlash3DIV+0x8>)
20021806:	8018      	strh	r0, [r3, #0]
20021808:	4770      	bx	lr
2002180a:	bf00      	nop
2002180c:	20042c0e 	.word	0x20042c0e

20021810 <BSP_GetOtpBase>:
20021810:	4800      	ldr	r0, [pc, #0]	@ (20021814 <BSP_GetOtpBase+0x4>)
20021812:	4770      	bx	lr
20021814:	1400e000 	.word	0x1400e000

20021818 <pmu_ldo_inc>:
20021818:	2000      	movs	r0, #0
2002181a:	4770      	bx	lr

2002181c <pmu_ldo_recover>:
2002181c:	2000      	movs	r0, #0
2002181e:	4770      	bx	lr

20021820 <hw_preinit0>:
20021820:	4770      	bx	lr
	...

20021824 <mpu_dcache_clean>:
20021824:	f1b0 4fc0 	cmp.w	r0, #1610612736	@ 0x60000000
20021828:	b570      	push	{r4, r5, r6, lr}
2002182a:	d336      	bcc.n	2002189a <mpu_dcache_clean+0x76>
2002182c:	f5b1 4f80 	cmp.w	r1, #16384	@ 0x4000
20021830:	d921      	bls.n	20021876 <mpu_dcache_clean+0x52>
20021832:	2300      	movs	r3, #0
20021834:	491a      	ldr	r1, [pc, #104]	@ (200218a0 <mpu_dcache_clean+0x7c>)
20021836:	f8c1 3084 	str.w	r3, [r1, #132]	@ 0x84
2002183a:	f3bf 8f4f 	dsb	sy
2002183e:	f643 74e0 	movw	r4, #16352	@ 0x3fe0
20021842:	f8d1 3080 	ldr.w	r3, [r1, #128]	@ 0x80
20021846:	f3c3 00c9 	ubfx	r0, r3, #3, #10
2002184a:	f3c3 334e 	ubfx	r3, r3, #13, #15
2002184e:	015b      	lsls	r3, r3, #5
20021850:	4602      	mov	r2, r0
20021852:	ea03 0604 	and.w	r6, r3, r4
20021856:	ea46 7582 	orr.w	r5, r6, r2, lsl #30
2002185a:	3a01      	subs	r2, #1
2002185c:	f8c1 526c 	str.w	r5, [r1, #620]	@ 0x26c
20021860:	d2f9      	bcs.n	20021856 <mpu_dcache_clean+0x32>
20021862:	3b20      	subs	r3, #32
20021864:	f113 0f20 	cmn.w	r3, #32
20021868:	d1f2      	bne.n	20021850 <mpu_dcache_clean+0x2c>
2002186a:	f3bf 8f4f 	dsb	sy
2002186e:	f3bf 8f6f 	isb	sy
20021872:	2001      	movs	r0, #1
20021874:	bd70      	pop	{r4, r5, r6, pc}
20021876:	b181      	cbz	r1, 2002189a <mpu_dcache_clean+0x76>
20021878:	f000 031f 	and.w	r3, r0, #31
2002187c:	440b      	add	r3, r1
2002187e:	f3bf 8f4f 	dsb	sy
20021882:	4907      	ldr	r1, [pc, #28]	@ (200218a0 <mpu_dcache_clean+0x7c>)
20021884:	4403      	add	r3, r0
20021886:	f8c1 0268 	str.w	r0, [r1, #616]	@ 0x268
2002188a:	3020      	adds	r0, #32
2002188c:	1a1a      	subs	r2, r3, r0
2002188e:	2a00      	cmp	r2, #0
20021890:	dcf9      	bgt.n	20021886 <mpu_dcache_clean+0x62>
20021892:	f3bf 8f4f 	dsb	sy
20021896:	f3bf 8f6f 	isb	sy
2002189a:	2000      	movs	r0, #0
2002189c:	e7ea      	b.n	20021874 <mpu_dcache_clean+0x50>
2002189e:	bf00      	nop
200218a0:	e000ed00 	.word	0xe000ed00

200218a4 <cache_disable>:
200218a4:	b570      	push	{r4, r5, r6, lr}
200218a6:	f3bf 8f4f 	dsb	sy
200218aa:	f3bf 8f6f 	isb	sy
200218ae:	4a18      	ldr	r2, [pc, #96]	@ (20021910 <cache_disable+0x6c>)
200218b0:	6953      	ldr	r3, [r2, #20]
200218b2:	f423 3300 	bic.w	r3, r3, #131072	@ 0x20000
200218b6:	6153      	str	r3, [r2, #20]
200218b8:	2300      	movs	r3, #0
200218ba:	f8c2 3250 	str.w	r3, [r2, #592]	@ 0x250
200218be:	f3bf 8f4f 	dsb	sy
200218c2:	f3bf 8f6f 	isb	sy
200218c6:	f8c2 3084 	str.w	r3, [r2, #132]	@ 0x84
200218ca:	f3bf 8f4f 	dsb	sy
200218ce:	6953      	ldr	r3, [r2, #20]
200218d0:	f423 3380 	bic.w	r3, r3, #65536	@ 0x10000
200218d4:	6153      	str	r3, [r2, #20]
200218d6:	f3bf 8f4f 	dsb	sy
200218da:	f643 74e0 	movw	r4, #16352	@ 0x3fe0
200218de:	f8d2 3080 	ldr.w	r3, [r2, #128]	@ 0x80
200218e2:	f3c3 00c9 	ubfx	r0, r3, #3, #10
200218e6:	f3c3 334e 	ubfx	r3, r3, #13, #15
200218ea:	015b      	lsls	r3, r3, #5
200218ec:	4601      	mov	r1, r0
200218ee:	ea03 0604 	and.w	r6, r3, r4
200218f2:	ea46 7581 	orr.w	r5, r6, r1, lsl #30
200218f6:	3901      	subs	r1, #1
200218f8:	f8c2 5274 	str.w	r5, [r2, #628]	@ 0x274
200218fc:	d2f9      	bcs.n	200218f2 <cache_disable+0x4e>
200218fe:	3b20      	subs	r3, #32
20021900:	f113 0f20 	cmn.w	r3, #32
20021904:	d1f2      	bne.n	200218ec <cache_disable+0x48>
20021906:	f3bf 8f4f 	dsb	sy
2002190a:	f3bf 8f6f 	isb	sy
2002190e:	bd70      	pop	{r4, r5, r6, pc}
20021910:	e000ed00 	.word	0xe000ed00

20021914 <SystemPowerOnModeInit>:
20021914:	4770      	bx	lr

20021916 <SystemPowerOnModeGet>:
20021916:	2000      	movs	r0, #0
20021918:	4770      	bx	lr
	...

2002191c <SystemInit>:
2002191c:	b508      	push	{r3, lr}
2002191e:	4a0e      	ldr	r2, [pc, #56]	@ (20021958 <SystemInit+0x3c>)
20021920:	4b0e      	ldr	r3, [pc, #56]	@ (2002195c <SystemInit+0x40>)
20021922:	609a      	str	r2, [r3, #8]
20021924:	f8d3 2088 	ldr.w	r2, [r3, #136]	@ 0x88
20021928:	f042 023f 	orr.w	r2, r2, #63	@ 0x3f
2002192c:	f8c3 2088 	str.w	r2, [r3, #136]	@ 0x88
20021930:	f8d3 2088 	ldr.w	r2, [r3, #136]	@ 0x88
20021934:	f442 0270 	orr.w	r2, r2, #15728640	@ 0xf00000
20021938:	f8c3 2088 	str.w	r2, [r3, #136]	@ 0x88
2002193c:	f7ff ff70 	bl	20021820 <hw_preinit0>
20021940:	f7ff ffb0 	bl	200218a4 <cache_disable>
20021944:	f7fe fcb2 	bl	200202ac <mpu_config>
20021948:	f7fe fcb1 	bl	200202ae <cache_enable>
2002194c:	f7ff ffe2 	bl	20021914 <SystemPowerOnModeInit>
20021950:	4b03      	ldr	r3, [pc, #12]	@ (20021960 <SystemInit+0x44>)
20021952:	4a04      	ldr	r2, [pc, #16]	@ (20021964 <SystemInit+0x48>)
20021954:	601a      	str	r2, [r3, #0]
20021956:	bd08      	pop	{r3, pc}
20021958:	20020000 	.word	0x20020000
2002195c:	e000ed00 	.word	0xe000ed00
20021960:	20042c14 	.word	0x20042c14
20021964:	017d7840 	.word	0x017d7840

20021968 <Reset_Handler>:
20021968:	f8df d048 	ldr.w	sp, [pc, #72]	@ 200219b4 <ACPU2HCPU_IRQHandler+0x2>
2002196c:	4812      	ldr	r0, [pc, #72]	@ (200219b8 <ACPU2HCPU_IRQHandler+0x6>)
2002196e:	f380 880a 	msr	MSPLIM, r0
20021972:	f7ff ffd3 	bl	2002191c <SystemInit>
20021976:	4c11      	ldr	r4, [pc, #68]	@ (200219bc <ACPU2HCPU_IRQHandler+0xa>)
20021978:	4d11      	ldr	r5, [pc, #68]	@ (200219c0 <ACPU2HCPU_IRQHandler+0xe>)
2002197a:	42ac      	cmp	r4, r5
2002197c:	da09      	bge.n	20021992 <Reset_Handler+0x2a>
2002197e:	6821      	ldr	r1, [r4, #0]
20021980:	6862      	ldr	r2, [r4, #4]
20021982:	68a3      	ldr	r3, [r4, #8]
20021984:	3b04      	subs	r3, #4
20021986:	bfa2      	ittt	ge
20021988:	58c8      	ldrge	r0, [r1, r3]
2002198a:	50d0      	strge	r0, [r2, r3]
2002198c:	e7fa      	bge.n	20021984 <Reset_Handler+0x1c>
2002198e:	340c      	adds	r4, #12
20021990:	e7f3      	b.n	2002197a <Reset_Handler+0x12>
20021992:	4b0c      	ldr	r3, [pc, #48]	@ (200219c4 <ACPU2HCPU_IRQHandler+0x12>)
20021994:	4c0c      	ldr	r4, [pc, #48]	@ (200219c8 <ACPU2HCPU_IRQHandler+0x16>)
20021996:	42a3      	cmp	r3, r4
20021998:	da08      	bge.n	200219ac <Reset_Handler+0x44>
2002199a:	6819      	ldr	r1, [r3, #0]
2002199c:	685a      	ldr	r2, [r3, #4]
2002199e:	2000      	movs	r0, #0
200219a0:	3a04      	subs	r2, #4
200219a2:	bfa4      	itt	ge
200219a4:	5088      	strge	r0, [r1, r2]
200219a6:	e7fb      	bge.n	200219a0 <Reset_Handler+0x38>
200219a8:	3308      	adds	r3, #8
200219aa:	e7f4      	b.n	20021996 <Reset_Handler+0x2e>
200219ac:	f7ff fa94 	bl	20020ed8 <entry>

200219b0 <HardFault_Handler>:
200219b0:	e7fe      	b.n	200219b0 <HardFault_Handler>

200219b2 <ACPU2HCPU_IRQHandler>:
200219b2:	e7fe      	b.n	200219b2 <ACPU2HCPU_IRQHandler>
200219b4:	20042000 	.word	0x20042000
200219b8:	20040000 	.word	0x20040000
200219bc:	20028368 	.word	0x20028368
200219c0:	20028374 	.word	0x20028374
200219c4:	20028374 	.word	0x20028374
200219c8:	2002837c 	.word	0x2002837c

200219cc <__aeabi_unwind_cpp_pr0>:
200219cc:	2000      	movs	r0, #0
200219ce:	4770      	bx	lr

200219d0 <HAL_GetTick>:
200219d0:	4b01      	ldr	r3, [pc, #4]	@ (200219d8 <HAL_GetTick+0x8>)
200219d2:	6818      	ldr	r0, [r3, #0]
200219d4:	4770      	bx	lr
200219d6:	bf00      	nop
200219d8:	2004ca18 	.word	0x2004ca18

200219dc <HAL_Delay_us_>:
200219dc:	b538      	push	{r3, r4, r5, lr}
200219de:	4604      	mov	r4, r0
200219e0:	4d16      	ldr	r5, [pc, #88]	@ (20021a3c <HAL_Delay_us_+0x60>)
200219e2:	b128      	cbz	r0, 200219f0 <HAL_Delay_us_+0x14>
200219e4:	682b      	ldr	r3, [r5, #0]
200219e6:	b11b      	cbz	r3, 200219f0 <HAL_Delay_us_+0x14>
200219e8:	f1b4 7f80 	cmp.w	r4, #16777216	@ 0x1000000
200219ec:	d90a      	bls.n	20021a04 <HAL_Delay_us_+0x28>
200219ee:	e7fe      	b.n	200219ee <HAL_Delay_us_+0x12>
200219f0:	2000      	movs	r0, #0
200219f2:	f002 ff3f 	bl	20024874 <HAL_RCC_GetHCLKFreq>
200219f6:	4b12      	ldr	r3, [pc, #72]	@ (20021a40 <HAL_Delay_us_+0x64>)
200219f8:	fbb0 f0f3 	udiv	r0, r0, r3
200219fc:	6028      	str	r0, [r5, #0]
200219fe:	2c00      	cmp	r4, #0
20021a00:	d1f2      	bne.n	200219e8 <HAL_Delay_us_+0xc>
20021a02:	bd38      	pop	{r3, r4, r5, pc}
20021a04:	4a0f      	ldr	r2, [pc, #60]	@ (20021a44 <HAL_Delay_us_+0x68>)
20021a06:	6813      	ldr	r3, [r2, #0]
20021a08:	f013 0301 	ands.w	r3, r3, #1
20021a0c:	d10d      	bne.n	20021a2a <HAL_Delay_us_+0x4e>
20021a0e:	480e      	ldr	r0, [pc, #56]	@ (20021a48 <HAL_Delay_us_+0x6c>)
20021a10:	f8d0 10fc 	ldr.w	r1, [r0, #252]	@ 0xfc
20021a14:	f041 7180 	orr.w	r1, r1, #16777216	@ 0x1000000
20021a18:	f8c0 10fc 	str.w	r1, [r0, #252]	@ 0xfc
20021a1c:	6053      	str	r3, [r2, #4]
20021a1e:	6813      	ldr	r3, [r2, #0]
20021a20:	f443 3300 	orr.w	r3, r3, #131072	@ 0x20000
20021a24:	f043 0301 	orr.w	r3, r3, #1
20021a28:	6013      	str	r3, [r2, #0]
20021a2a:	682b      	ldr	r3, [r5, #0]
20021a2c:	4a05      	ldr	r2, [pc, #20]	@ (20021a44 <HAL_Delay_us_+0x68>)
20021a2e:	435c      	muls	r4, r3
20021a30:	6851      	ldr	r1, [r2, #4]
20021a32:	6853      	ldr	r3, [r2, #4]
20021a34:	1a5b      	subs	r3, r3, r1
20021a36:	429c      	cmp	r4, r3
20021a38:	d8fb      	bhi.n	20021a32 <HAL_Delay_us_+0x56>
20021a3a:	e7e2      	b.n	20021a02 <HAL_Delay_us_+0x26>
20021a3c:	2004ca14 	.word	0x2004ca14
20021a40:	000f4240 	.word	0x000f4240
20021a44:	e0001000 	.word	0xe0001000
20021a48:	e000ed00 	.word	0xe000ed00

20021a4c <HAL_Delay_us2_>:
20021a4c:	b537      	push	{r0, r1, r2, r4, r5, lr}
20021a4e:	9001      	str	r0, [sp, #4]
20021a50:	f04f 20e0 	mov.w	r0, #3758153728	@ 0xe000e000
20021a54:	f44f 727a 	mov.w	r2, #1000	@ 0x3e8
20021a58:	6944      	ldr	r4, [r0, #20]
20021a5a:	9b01      	ldr	r3, [sp, #4]
20021a5c:	4363      	muls	r3, r4
20021a5e:	fbb3 f3f2 	udiv	r3, r3, r2
20021a62:	9301      	str	r3, [sp, #4]
20021a64:	2300      	movs	r3, #0
20021a66:	6981      	ldr	r1, [r0, #24]
20021a68:	6982      	ldr	r2, [r0, #24]
20021a6a:	428a      	cmp	r2, r1
20021a6c:	d0fc      	beq.n	20021a68 <HAL_Delay_us2_+0x1c>
20021a6e:	bf25      	ittet	cs
20021a70:	1aa5      	subcs	r5, r4, r2
20021a72:	195b      	addcs	r3, r3, r5
20021a74:	185b      	addcc	r3, r3, r1
20021a76:	185b      	addcs	r3, r3, r1
20021a78:	9901      	ldr	r1, [sp, #4]
20021a7a:	bf38      	it	cc
20021a7c:	1a9b      	subcc	r3, r3, r2
20021a7e:	4299      	cmp	r1, r3
20021a80:	d801      	bhi.n	20021a86 <HAL_Delay_us2_+0x3a>
20021a82:	b003      	add	sp, #12
20021a84:	bd30      	pop	{r4, r5, pc}
20021a86:	4611      	mov	r1, r2
20021a88:	e7ee      	b.n	20021a68 <HAL_Delay_us2_+0x1c>

20021a8a <HAL_Delay_us>:
20021a8a:	4603      	mov	r3, r0
20021a8c:	b570      	push	{r4, r5, r6, lr}
20021a8e:	b1b8      	cbz	r0, 20021ac0 <HAL_Delay_us+0x36>
20021a90:	f242 7510 	movw	r5, #10000	@ 0x2710
20021a94:	f04f 26e0 	mov.w	r6, #3758153728	@ 0xe000e000
20021a98:	42ab      	cmp	r3, r5
20021a9a:	bf84      	itt	hi
20021a9c:	f5a3 541c 	subhi.w	r4, r3, #9984	@ 0x2700
20021aa0:	f242 7310 	movwhi	r3, #10000	@ 0x2710
20021aa4:	6932      	ldr	r2, [r6, #16]
20021aa6:	bf98      	it	ls
20021aa8:	2400      	movls	r4, #0
20021aaa:	4618      	mov	r0, r3
20021aac:	bf88      	it	hi
20021aae:	3c10      	subhi	r4, #16
20021ab0:	07d3      	lsls	r3, r2, #31
20021ab2:	d508      	bpl.n	20021ac6 <HAL_Delay_us+0x3c>
20021ab4:	f7ff ffca 	bl	20021a4c <HAL_Delay_us2_>
20021ab8:	4623      	mov	r3, r4
20021aba:	2c00      	cmp	r4, #0
20021abc:	d1ec      	bne.n	20021a98 <HAL_Delay_us+0xe>
20021abe:	e001      	b.n	20021ac4 <HAL_Delay_us+0x3a>
20021ac0:	f7ff ff8c 	bl	200219dc <HAL_Delay_us_>
20021ac4:	bd70      	pop	{r4, r5, r6, pc}
20021ac6:	f7ff ff89 	bl	200219dc <HAL_Delay_us_>
20021aca:	e7f5      	b.n	20021ab8 <HAL_Delay_us+0x2e>

20021acc <WDT_IRQHandler>:
20021acc:	4770      	bx	lr

20021ace <DBG_Trigger_IRQHandler>:
20021ace:	4770      	bx	lr

20021ad0 <NMI_Handler>:
20021ad0:	b508      	push	{r3, lr}
20021ad2:	4b05      	ldr	r3, [pc, #20]	@ (20021ae8 <NMI_Handler+0x18>)
20021ad4:	6a1b      	ldr	r3, [r3, #32]
20021ad6:	005b      	lsls	r3, r3, #1
20021ad8:	d502      	bpl.n	20021ae0 <NMI_Handler+0x10>
20021ada:	f7ff fff8 	bl	20021ace <DBG_Trigger_IRQHandler>
20021ade:	bd08      	pop	{r3, pc}
20021ae0:	f7ff fff4 	bl	20021acc <WDT_IRQHandler>
20021ae4:	e7fb      	b.n	20021ade <NMI_Handler+0xe>
20021ae6:	bf00      	nop
20021ae8:	5000b000 	.word	0x5000b000

20021aec <HAL_AES_run_help>:
20021aec:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20021aee:	4615      	mov	r5, r2
20021af0:	461e      	mov	r6, r3
20021af2:	460b      	mov	r3, r1
20021af4:	f101 4270 	add.w	r2, r1, #4026531840	@ 0xf0000000
20021af8:	4c13      	ldr	r4, [pc, #76]	@ (20021b48 <HAL_AES_run_help+0x5c>)
20021afa:	f1b2 5f80 	cmp.w	r2, #268435456	@ 0x10000000
20021afe:	bf38      	it	cc
20021b00:	f101 43a0 	addcc.w	r3, r1, #1342177280	@ 0x50000000
20021b04:	6163      	str	r3, [r4, #20]
20021b06:	462b      	mov	r3, r5
20021b08:	4607      	mov	r7, r0
20021b0a:	f105 4270 	add.w	r2, r5, #4026531840	@ 0xf0000000
20021b0e:	f1b2 5f80 	cmp.w	r2, #268435456	@ 0x10000000
20021b12:	bf38      	it	cc
20021b14:	f105 43a0 	addcc.w	r3, r5, #1342177280	@ 0x50000000
20021b18:	61a3      	str	r3, [r4, #24]
20021b1a:	f106 030f 	add.w	r3, r6, #15
20021b1e:	111b      	asrs	r3, r3, #4
20021b20:	61e3      	str	r3, [r4, #28]
20021b22:	4608      	mov	r0, r1
20021b24:	6923      	ldr	r3, [r4, #16]
20021b26:	b10f      	cbz	r7, 20021b2c <HAL_AES_run_help+0x40>
20021b28:	ea43 13c7 	orr.w	r3, r3, r7, lsl #7
20021b2c:	6123      	str	r3, [r4, #16]
20021b2e:	4631      	mov	r1, r6
20021b30:	f7ff fe78 	bl	20021824 <mpu_dcache_clean>
20021b34:	4631      	mov	r1, r6
20021b36:	4628      	mov	r0, r5
20021b38:	f7ff fe74 	bl	20021824 <mpu_dcache_clean>
20021b3c:	4a02      	ldr	r2, [pc, #8]	@ (20021b48 <HAL_AES_run_help+0x5c>)
20021b3e:	6813      	ldr	r3, [r2, #0]
20021b40:	f043 0301 	orr.w	r3, r3, #1
20021b44:	6013      	str	r3, [r2, #0]
20021b46:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20021b48:	5000d000 	.word	0x5000d000

20021b4c <HAL_AES_reset>:
20021b4c:	2202      	movs	r2, #2
20021b4e:	2000      	movs	r0, #0
20021b50:	4b01      	ldr	r3, [pc, #4]	@ (20021b58 <HAL_AES_reset+0xc>)
20021b52:	601a      	str	r2, [r3, #0]
20021b54:	6018      	str	r0, [r3, #0]
20021b56:	4770      	bx	lr
20021b58:	5000d000 	.word	0x5000d000

20021b5c <HAL_AES_init>:
20021b5c:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20021b5e:	4604      	mov	r4, r0
20021b60:	200c      	movs	r0, #12
20021b62:	461e      	mov	r6, r3
20021b64:	460d      	mov	r5, r1
20021b66:	4617      	mov	r7, r2
20021b68:	f002 ffd8 	bl	20024b1c <HAL_RCC_EnableModule>
20021b6c:	4b1c      	ldr	r3, [pc, #112]	@ (20021be0 <HAL_AES_init+0x84>)
20021b6e:	685b      	ldr	r3, [r3, #4]
20021b70:	07db      	lsls	r3, r3, #31
20021b72:	d501      	bpl.n	20021b78 <HAL_AES_init+0x1c>
20021b74:	f7ff ffea 	bl	20021b4c <HAL_AES_reset>
20021b78:	fab4 f184 	clz	r1, r4
20021b7c:	2d18      	cmp	r5, #24
20021b7e:	ea4f 1151 	mov.w	r1, r1, lsr #5
20021b82:	ea4f 1141 	mov.w	r1, r1, lsl #5
20021b86:	d01b      	beq.n	20021bc0 <HAL_AES_init+0x64>
20021b88:	2d20      	cmp	r5, #32
20021b8a:	d01b      	beq.n	20021bc4 <HAL_AES_init+0x68>
20021b8c:	2d10      	cmp	r5, #16
20021b8e:	d124      	bne.n	20021bda <HAL_AES_init+0x7e>
20021b90:	2300      	movs	r3, #0
20021b92:	b164      	cbz	r4, 20021bae <HAL_AES_init+0x52>
20021b94:	4620      	mov	r0, r4
20021b96:	4a13      	ldr	r2, [pc, #76]	@ (20021be4 <HAL_AES_init+0x88>)
20021b98:	f025 0503 	bic.w	r5, r5, #3
20021b9c:	4425      	add	r5, r4
20021b9e:	1b12      	subs	r2, r2, r4
20021ba0:	1814      	adds	r4, r2, r0
20021ba2:	f850 cb04 	ldr.w	ip, [r0], #4
20021ba6:	4285      	cmp	r5, r0
20021ba8:	f8c4 c000 	str.w	ip, [r4]
20021bac:	d1f8      	bne.n	20021ba0 <HAL_AES_init+0x44>
20021bae:	4331      	orrs	r1, r6
20021bb0:	ea41 01c3 	orr.w	r1, r1, r3, lsl #3
20021bb4:	4b0a      	ldr	r3, [pc, #40]	@ (20021be0 <HAL_AES_init+0x84>)
20021bb6:	6119      	str	r1, [r3, #16]
20021bb8:	b106      	cbz	r6, 20021bbc <HAL_AES_init+0x60>
20021bba:	b92f      	cbnz	r7, 20021bc8 <HAL_AES_init+0x6c>
20021bbc:	2000      	movs	r0, #0
20021bbe:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20021bc0:	2301      	movs	r3, #1
20021bc2:	e7e6      	b.n	20021b92 <HAL_AES_init+0x36>
20021bc4:	2302      	movs	r3, #2
20021bc6:	e7e4      	b.n	20021b92 <HAL_AES_init+0x36>
20021bc8:	683a      	ldr	r2, [r7, #0]
20021bca:	621a      	str	r2, [r3, #32]
20021bcc:	687a      	ldr	r2, [r7, #4]
20021bce:	625a      	str	r2, [r3, #36]	@ 0x24
20021bd0:	68ba      	ldr	r2, [r7, #8]
20021bd2:	629a      	str	r2, [r3, #40]	@ 0x28
20021bd4:	68fa      	ldr	r2, [r7, #12]
20021bd6:	62da      	str	r2, [r3, #44]	@ 0x2c
20021bd8:	e7f0      	b.n	20021bbc <HAL_AES_init+0x60>
20021bda:	f04f 30ff 	mov.w	r0, #4294967295
20021bde:	e7ee      	b.n	20021bbe <HAL_AES_init+0x62>
20021be0:	5000d000 	.word	0x5000d000
20021be4:	5000d030 	.word	0x5000d030

20021be8 <HAL_AES_run>:
20021be8:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20021bea:	2708      	movs	r7, #8
20021bec:	4e17      	ldr	r6, [pc, #92]	@ (20021c4c <HAL_AES_run+0x64>)
20021bee:	4614      	mov	r4, r2
20021bf0:	461d      	mov	r5, r3
20021bf2:	f8c6 7088 	str.w	r7, [r6, #136]	@ 0x88
20021bf6:	f3bf 8f4f 	dsb	sy
20021bfa:	f3bf 8f6f 	isb	sy
20021bfe:	2700      	movs	r7, #0
20021c00:	4e13      	ldr	r6, [pc, #76]	@ (20021c50 <HAL_AES_run+0x68>)
20021c02:	60f7      	str	r7, [r6, #12]
20021c04:	f7ff ff72 	bl	20021aec <HAL_AES_run_help>
20021c08:	6873      	ldr	r3, [r6, #4]
20021c0a:	07db      	lsls	r3, r3, #31
20021c0c:	d4fc      	bmi.n	20021c08 <HAL_AES_run+0x20>
20021c0e:	68b0      	ldr	r0, [r6, #8]
20021c10:	f000 0006 	and.w	r0, r0, #6
20021c14:	3800      	subs	r0, #0
20021c16:	bf18      	it	ne
20021c18:	2001      	movne	r0, #1
20021c1a:	f1b4 4fc0 	cmp.w	r4, #1610612736	@ 0x60000000
20021c1e:	d314      	bcc.n	20021c4a <HAL_AES_run+0x62>
20021c20:	2d00      	cmp	r5, #0
20021c22:	dd12      	ble.n	20021c4a <HAL_AES_run+0x62>
20021c24:	f004 031f 	and.w	r3, r4, #31
20021c28:	442b      	add	r3, r5
20021c2a:	f024 021f 	bic.w	r2, r4, #31
20021c2e:	f3bf 8f4f 	dsb	sy
20021c32:	4c08      	ldr	r4, [pc, #32]	@ (20021c54 <HAL_AES_run+0x6c>)
20021c34:	4413      	add	r3, r2
20021c36:	f8c4 225c 	str.w	r2, [r4, #604]	@ 0x25c
20021c3a:	3220      	adds	r2, #32
20021c3c:	1a99      	subs	r1, r3, r2
20021c3e:	2900      	cmp	r1, #0
20021c40:	dcf9      	bgt.n	20021c36 <HAL_AES_run+0x4e>
20021c42:	f3bf 8f4f 	dsb	sy
20021c46:	f3bf 8f6f 	isb	sy
20021c4a:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20021c4c:	e000e100 	.word	0xe000e100
20021c50:	5000d000 	.word	0x5000d000
20021c54:	e000ed00 	.word	0xe000ed00

20021c58 <HAL_NVIC_EnableIRQ>:
20021c58:	2800      	cmp	r0, #0
20021c5a:	da00      	bge.n	20021c5e <HAL_NVIC_EnableIRQ+0x6>
20021c5c:	e7fe      	b.n	20021c5c <HAL_NVIC_EnableIRQ+0x4>
20021c5e:	2301      	movs	r3, #1
20021c60:	0941      	lsrs	r1, r0, #5
20021c62:	4a03      	ldr	r2, [pc, #12]	@ (20021c70 <HAL_NVIC_EnableIRQ+0x18>)
20021c64:	f000 001f 	and.w	r0, r0, #31
20021c68:	4083      	lsls	r3, r0
20021c6a:	f842 3021 	str.w	r3, [r2, r1, lsl #2]
20021c6e:	4770      	bx	lr
20021c70:	e000e100 	.word	0xe000e100

20021c74 <HAL_NVIC_DisableIRQ>:
20021c74:	2800      	cmp	r0, #0
20021c76:	da00      	bge.n	20021c7a <HAL_NVIC_DisableIRQ+0x6>
20021c78:	e7fe      	b.n	20021c78 <HAL_NVIC_DisableIRQ+0x4>
20021c7a:	2201      	movs	r2, #1
20021c7c:	4906      	ldr	r1, [pc, #24]	@ (20021c98 <HAL_NVIC_DisableIRQ+0x24>)
20021c7e:	0943      	lsrs	r3, r0, #5
20021c80:	f000 001f 	and.w	r0, r0, #31
20021c84:	4082      	lsls	r2, r0
20021c86:	3320      	adds	r3, #32
20021c88:	f841 2023 	str.w	r2, [r1, r3, lsl #2]
20021c8c:	f3bf 8f4f 	dsb	sy
20021c90:	f3bf 8f6f 	isb	sy
20021c94:	4770      	bx	lr
20021c96:	bf00      	nop
20021c98:	e000e100 	.word	0xe000e100

20021c9c <DMA_IsChannelOwner>:
20021c9c:	b510      	push	{r4, lr}
20021c9e:	4911      	ldr	r1, [pc, #68]	@ (20021ce4 <DMA_IsChannelOwner+0x48>)
20021ca0:	6cc3      	ldr	r3, [r0, #76]	@ 0x4c
20021ca2:	4602      	mov	r2, r0
20021ca4:	428b      	cmp	r3, r1
20021ca6:	d003      	beq.n	20021cb0 <DMA_IsChannelOwner+0x14>
20021ca8:	490f      	ldr	r1, [pc, #60]	@ (20021ce8 <DMA_IsChannelOwner+0x4c>)
20021caa:	428b      	cmp	r3, r1
20021cac:	d007      	beq.n	20021cbe <DMA_IsChannelOwner+0x22>
20021cae:	e7fe      	b.n	20021cae <DMA_IsChannelOwner+0x12>
20021cb0:	4b0e      	ldr	r3, [pc, #56]	@ (20021cec <DMA_IsChannelOwner+0x50>)
20021cb2:	6d10      	ldr	r0, [r2, #80]	@ 0x50
20021cb4:	281f      	cmp	r0, #31
20021cb6:	ea4f 0190 	mov.w	r1, r0, lsr #2
20021cba:	d902      	bls.n	20021cc2 <DMA_IsChannelOwner+0x26>
20021cbc:	e7fe      	b.n	20021cbc <DMA_IsChannelOwner+0x20>
20021cbe:	4b0c      	ldr	r3, [pc, #48]	@ (20021cf0 <DMA_IsChannelOwner+0x54>)
20021cc0:	e7f7      	b.n	20021cb2 <DMA_IsChannelOwner+0x16>
20021cc2:	f3ef 8410 	mrs	r4, PRIMASK
20021cc6:	2001      	movs	r0, #1
20021cc8:	f380 8810 	msr	PRIMASK, r0
20021ccc:	eb03 00c1 	add.w	r0, r3, r1, lsl #3
20021cd0:	7900      	ldrb	r0, [r0, #4]
20021cd2:	b120      	cbz	r0, 20021cde <DMA_IsChannelOwner+0x42>
20021cd4:	f853 0031 	ldr.w	r0, [r3, r1, lsl #3]
20021cd8:	1a83      	subs	r3, r0, r2
20021cda:	4258      	negs	r0, r3
20021cdc:	4158      	adcs	r0, r3
20021cde:	f384 8810 	msr	PRIMASK, r4
20021ce2:	bd10      	pop	{r4, pc}
20021ce4:	50081000 	.word	0x50081000
20021ce8:	40001000 	.word	0x40001000
20021cec:	2004ca5c 	.word	0x2004ca5c
20021cf0:	2004ca1c 	.word	0x2004ca1c

20021cf4 <DMA_FreeChannel.isra.0>:
20021cf4:	b538      	push	{r3, r4, r5, lr}
20021cf6:	4a13      	ldr	r2, [pc, #76]	@ (20021d44 <DMA_FreeChannel.isra.0+0x50>)
20021cf8:	6cc3      	ldr	r3, [r0, #76]	@ 0x4c
20021cfa:	4293      	cmp	r3, r2
20021cfc:	d003      	beq.n	20021d06 <DMA_FreeChannel.isra.0+0x12>
20021cfe:	4a12      	ldr	r2, [pc, #72]	@ (20021d48 <DMA_FreeChannel.isra.0+0x54>)
20021d00:	4293      	cmp	r3, r2
20021d02:	d008      	beq.n	20021d16 <DMA_FreeChannel.isra.0+0x22>
20021d04:	e7fe      	b.n	20021d04 <DMA_FreeChannel.isra.0+0x10>
20021d06:	2132      	movs	r1, #50	@ 0x32
20021d08:	4a10      	ldr	r2, [pc, #64]	@ (20021d4c <DMA_FreeChannel.isra.0+0x58>)
20021d0a:	6d04      	ldr	r4, [r0, #80]	@ 0x50
20021d0c:	2c1f      	cmp	r4, #31
20021d0e:	ea4f 0394 	mov.w	r3, r4, lsr #2
20021d12:	d903      	bls.n	20021d1c <DMA_FreeChannel.isra.0+0x28>
20021d14:	e7fe      	b.n	20021d14 <DMA_FreeChannel.isra.0+0x20>
20021d16:	2102      	movs	r1, #2
20021d18:	4a0d      	ldr	r2, [pc, #52]	@ (20021d50 <DMA_FreeChannel.isra.0+0x5c>)
20021d1a:	e7f6      	b.n	20021d0a <DMA_FreeChannel.isra.0+0x16>
20021d1c:	f3ef 8410 	mrs	r4, PRIMASK
20021d20:	2501      	movs	r5, #1
20021d22:	f385 8810 	msr	PRIMASK, r5
20021d26:	eb02 05c3 	add.w	r5, r2, r3, lsl #3
20021d2a:	f852 2033 	ldr.w	r2, [r2, r3, lsl #3]
20021d2e:	4290      	cmp	r0, r2
20021d30:	d105      	bne.n	20021d3e <DMA_FreeChannel.isra.0+0x4a>
20021d32:	1858      	adds	r0, r3, r1
20021d34:	b240      	sxtb	r0, r0
20021d36:	f7ff ff9d 	bl	20021c74 <HAL_NVIC_DisableIRQ>
20021d3a:	2300      	movs	r3, #0
20021d3c:	712b      	strb	r3, [r5, #4]
20021d3e:	f384 8810 	msr	PRIMASK, r4
20021d42:	bd38      	pop	{r3, r4, r5, pc}
20021d44:	50081000 	.word	0x50081000
20021d48:	40001000 	.word	0x40001000
20021d4c:	2004ca5c 	.word	0x2004ca5c
20021d50:	2004ca1c 	.word	0x2004ca1c

20021d54 <DMA_SetBurstSizeAndFix.part.0>:
20021d54:	6843      	ldr	r3, [r0, #4]
20021d56:	2b10      	cmp	r3, #16
20021d58:	d113      	bne.n	20021d82 <DMA_SetBurstSizeAndFix.part.0+0x2e>
20021d5a:	8c02      	ldrh	r2, [r0, #32]
20021d5c:	b11a      	cbz	r2, 20021d66 <DMA_SetBurstSizeAndFix.part.0+0x12>
20021d5e:	680b      	ldr	r3, [r1, #0]
20021d60:	f043 5380 	orr.w	r3, r3, #268435456	@ 0x10000000
20021d64:	600b      	str	r3, [r1, #0]
20021d66:	680b      	ldr	r3, [r1, #0]
20021d68:	f362 6319 	bfi	r3, r2, #24, #2
20021d6c:	600b      	str	r3, [r1, #0]
20021d6e:	6842      	ldr	r2, [r0, #4]
20021d70:	b94a      	cbnz	r2, 20021d86 <DMA_SetBurstSizeAndFix.part.0+0x32>
20021d72:	8c02      	ldrh	r2, [r0, #32]
20021d74:	b10a      	cbz	r2, 20021d7a <DMA_SetBurstSizeAndFix.part.0+0x26>
20021d76:	f043 5300 	orr.w	r3, r3, #536870912	@ 0x20000000
20021d7a:	f362 639b 	bfi	r3, r2, #26, #2
20021d7e:	600b      	str	r3, [r1, #0]
20021d80:	4770      	bx	lr
20021d82:	2203      	movs	r2, #3
20021d84:	e7ef      	b.n	20021d66 <DMA_SetBurstSizeAndFix.part.0+0x12>
20021d86:	2203      	movs	r2, #3
20021d88:	e7f7      	b.n	20021d7a <DMA_SetBurstSizeAndFix.part.0+0x26>

20021d8a <DMA_Init>:
20021d8a:	2302      	movs	r3, #2
20021d8c:	b537      	push	{r0, r1, r2, r4, r5, lr}
20021d8e:	f880 3031 	strb.w	r3, [r0, #49]	@ 0x31
20021d92:	f990 3057 	ldrsb.w	r3, [r0, #87]	@ 0x57
20021d96:	4604      	mov	r4, r0
20021d98:	2b00      	cmp	r3, #0
20021d9a:	bfa2      	ittt	ge
20021d9c:	6803      	ldrge	r3, [r0, #0]
20021d9e:	6a42      	ldrge	r2, [r0, #36]	@ 0x24
20021da0:	611a      	strge	r2, [r3, #16]
20021da2:	6805      	ldr	r5, [r0, #0]
20021da4:	6883      	ldr	r3, [r0, #8]
20021da6:	6829      	ldr	r1, [r5, #0]
20021da8:	f5b3 4f80 	cmp.w	r3, #16384	@ 0x4000
20021dac:	f36f 110e 	bfc	r1, #4, #11
20021db0:	d052      	beq.n	20021e58 <DMA_Init+0xce>
20021db2:	6a02      	ldr	r2, [r0, #32]
20021db4:	2a00      	cmp	r2, #0
20021db6:	d051      	beq.n	20021e5c <DMA_Init+0xd2>
20021db8:	f5b2 5f80 	cmp.w	r2, #4096	@ 0x1000
20021dbc:	bf14      	ite	ne
20021dbe:	f44f 5240 	movne.w	r2, #12288	@ 0x3000
20021dc2:	f44f 5200 	moveq.w	r2, #8192	@ 0x2000
20021dc6:	68e0      	ldr	r0, [r4, #12]
20021dc8:	4303      	orrs	r3, r0
20021dca:	6920      	ldr	r0, [r4, #16]
20021dcc:	4303      	orrs	r3, r0
20021dce:	6960      	ldr	r0, [r4, #20]
20021dd0:	4303      	orrs	r3, r0
20021dd2:	69a0      	ldr	r0, [r4, #24]
20021dd4:	4303      	orrs	r3, r0
20021dd6:	69e0      	ldr	r0, [r4, #28]
20021dd8:	4303      	orrs	r3, r0
20021dda:	430b      	orrs	r3, r1
20021ddc:	4313      	orrs	r3, r2
20021dde:	9301      	str	r3, [sp, #4]
20021de0:	f994 3057 	ldrsb.w	r3, [r4, #87]	@ 0x57
20021de4:	2b00      	cmp	r3, #0
20021de6:	da08      	bge.n	20021dfa <DMA_Init+0x70>
20021de8:	6d63      	ldr	r3, [r4, #84]	@ 0x54
20021dea:	f3c3 031e 	ubfx	r3, r3, #0, #31
20021dee:	2b01      	cmp	r3, #1
20021df0:	d803      	bhi.n	20021dfa <DMA_Init+0x70>
20021df2:	a901      	add	r1, sp, #4
20021df4:	1d20      	adds	r0, r4, #4
20021df6:	f7ff ffad 	bl	20021d54 <DMA_SetBurstSizeAndFix.part.0>
20021dfa:	9b01      	ldr	r3, [sp, #4]
20021dfc:	602b      	str	r3, [r5, #0]
20021dfe:	68a3      	ldr	r3, [r4, #8]
20021e00:	f5b3 4f80 	cmp.w	r3, #16384	@ 0x4000
20021e04:	d01f      	beq.n	20021e46 <DMA_Init+0xbc>
20021e06:	6d23      	ldr	r3, [r4, #80]	@ 0x50
20021e08:	f3c3 0387 	ubfx	r3, r3, #2, #8
20021e0c:	f3ef 8110 	mrs	r1, PRIMASK
20021e10:	2201      	movs	r2, #1
20021e12:	f382 8810 	msr	PRIMASK, r2
20021e16:	0758      	lsls	r0, r3, #29
20021e18:	6ce2      	ldr	r2, [r4, #76]	@ 0x4c
20021e1a:	d422      	bmi.n	20021e62 <DMA_Init+0xd8>
20021e1c:	253f      	movs	r5, #63	@ 0x3f
20021e1e:	f003 0307 	and.w	r3, r3, #7
20021e22:	f8d2 00a8 	ldr.w	r0, [r2, #168]	@ 0xa8
20021e26:	00db      	lsls	r3, r3, #3
20021e28:	409d      	lsls	r5, r3
20021e2a:	ea20 0005 	bic.w	r0, r0, r5
20021e2e:	f8c2 00a8 	str.w	r0, [r2, #168]	@ 0xa8
20021e32:	6ce0      	ldr	r0, [r4, #76]	@ 0x4c
20021e34:	6862      	ldr	r2, [r4, #4]
20021e36:	f8d0 50a8 	ldr.w	r5, [r0, #168]	@ 0xa8
20021e3a:	409a      	lsls	r2, r3
20021e3c:	432a      	orrs	r2, r5
20021e3e:	f8c0 20a8 	str.w	r2, [r0, #168]	@ 0xa8
20021e42:	f381 8810 	msr	PRIMASK, r1
20021e46:	69a2      	ldr	r2, [r4, #24]
20021e48:	f5b2 6f80 	cmp.w	r2, #1024	@ 0x400
20021e4c:	d01d      	beq.n	20021e8a <DMA_Init+0x100>
20021e4e:	f5b2 6f00 	cmp.w	r2, #2048	@ 0x800
20021e52:	d024      	beq.n	20021e9e <DMA_Init+0x114>
20021e54:	b1d2      	cbz	r2, 20021e8c <DMA_Init+0x102>
20021e56:	e7fe      	b.n	20021e56 <DMA_Init+0xcc>
20021e58:	2200      	movs	r2, #0
20021e5a:	e7b4      	b.n	20021dc6 <DMA_Init+0x3c>
20021e5c:	f44f 5280 	mov.w	r2, #4096	@ 0x1000
20021e60:	e7b1      	b.n	20021dc6 <DMA_Init+0x3c>
20021e62:	253f      	movs	r5, #63	@ 0x3f
20021e64:	f003 0303 	and.w	r3, r3, #3
20021e68:	f8d2 00ac 	ldr.w	r0, [r2, #172]	@ 0xac
20021e6c:	00db      	lsls	r3, r3, #3
20021e6e:	409d      	lsls	r5, r3
20021e70:	ea20 0005 	bic.w	r0, r0, r5
20021e74:	f8c2 00ac 	str.w	r0, [r2, #172]	@ 0xac
20021e78:	6ce0      	ldr	r0, [r4, #76]	@ 0x4c
20021e7a:	6862      	ldr	r2, [r4, #4]
20021e7c:	f8d0 50ac 	ldr.w	r5, [r0, #172]	@ 0xac
20021e80:	409a      	lsls	r2, r3
20021e82:	432a      	orrs	r2, r5
20021e84:	f8c0 20ac 	str.w	r2, [r0, #172]	@ 0xac
20021e88:	e7db      	b.n	20021e42 <DMA_Init+0xb8>
20021e8a:	2201      	movs	r2, #1
20021e8c:	6963      	ldr	r3, [r4, #20]
20021e8e:	f5b3 7f80 	cmp.w	r3, #256	@ 0x100
20021e92:	d006      	beq.n	20021ea2 <DMA_Init+0x118>
20021e94:	f5b3 7f00 	cmp.w	r3, #512	@ 0x200
20021e98:	d02c      	beq.n	20021ef4 <DMA_Init+0x16a>
20021e9a:	b11b      	cbz	r3, 20021ea4 <DMA_Init+0x11a>
20021e9c:	e7fe      	b.n	20021e9c <DMA_Init+0x112>
20021e9e:	2202      	movs	r2, #2
20021ea0:	e7f4      	b.n	20021e8c <DMA_Init+0x102>
20021ea2:	2301      	movs	r3, #1
20021ea4:	6921      	ldr	r1, [r4, #16]
20021ea6:	f1a1 0080 	sub.w	r0, r1, #128	@ 0x80
20021eaa:	4241      	negs	r1, r0
20021eac:	4141      	adcs	r1, r0
20021eae:	68e0      	ldr	r0, [r4, #12]
20021eb0:	f1a0 0540 	sub.w	r5, r0, #64	@ 0x40
20021eb4:	4268      	negs	r0, r5
20021eb6:	4168      	adcs	r0, r5
20021eb8:	68a5      	ldr	r5, [r4, #8]
20021eba:	2d10      	cmp	r5, #16
20021ebc:	bf1f      	itttt	ne
20021ebe:	f884 106d 	strbne.w	r1, [r4, #109]	@ 0x6d
20021ec2:	4619      	movne	r1, r3
20021ec4:	4613      	movne	r3, r2
20021ec6:	460a      	movne	r2, r1
20021ec8:	f884 306f 	strb.w	r3, [r4, #111]	@ 0x6f
20021ecc:	f884 206e 	strb.w	r2, [r4, #110]	@ 0x6e
20021ed0:	f04f 0300 	mov.w	r3, #0
20021ed4:	f04f 0201 	mov.w	r2, #1
20021ed8:	64a3      	str	r3, [r4, #72]	@ 0x48
20021eda:	bf06      	itte	eq
20021edc:	f884 006d 	strbeq.w	r0, [r4, #109]	@ 0x6d
20021ee0:	f884 106c 	strbeq.w	r1, [r4, #108]	@ 0x6c
20021ee4:	f884 006c 	strbne.w	r0, [r4, #108]	@ 0x6c
20021ee8:	f884 2031 	strb.w	r2, [r4, #49]	@ 0x31
20021eec:	f884 3030 	strb.w	r3, [r4, #48]	@ 0x30
20021ef0:	b003      	add	sp, #12
20021ef2:	bd30      	pop	{r4, r5, pc}
20021ef4:	2302      	movs	r3, #2
20021ef6:	e7d5      	b.n	20021ea4 <DMA_Init+0x11a>

20021ef8 <DMA_AllocChannel>:
20021ef8:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20021efa:	4b34      	ldr	r3, [pc, #208]	@ (20021fcc <DMA_AllocChannel+0xd4>)
20021efc:	6802      	ldr	r2, [r0, #0]
20021efe:	4604      	mov	r4, r0
20021f00:	4413      	add	r3, r2
20021f02:	2ba0      	cmp	r3, #160	@ 0xa0
20021f04:	d904      	bls.n	20021f10 <DMA_AllocChannel+0x18>
20021f06:	4b32      	ldr	r3, [pc, #200]	@ (20021fd0 <DMA_AllocChannel+0xd8>)
20021f08:	4413      	add	r3, r2
20021f0a:	2ba0      	cmp	r3, #160	@ 0xa0
20021f0c:	d90f      	bls.n	20021f2e <DMA_AllocChannel+0x36>
20021f0e:	e7fe      	b.n	20021f0e <DMA_AllocChannel+0x16>
20021f10:	2032      	movs	r0, #50	@ 0x32
20021f12:	f8df c0c8 	ldr.w	ip, [pc, #200]	@ 20021fdc <DMA_AllocChannel+0xe4>
20021f16:	4b2f      	ldr	r3, [pc, #188]	@ (20021fd4 <DMA_AllocChannel+0xdc>)
20021f18:	f3ef 8610 	mrs	r6, PRIMASK
20021f1c:	2701      	movs	r7, #1
20021f1e:	f387 8810 	msr	PRIMASK, r7
20021f22:	6d22      	ldr	r2, [r4, #80]	@ 0x50
20021f24:	2a1f      	cmp	r2, #31
20021f26:	ea4f 0592 	mov.w	r5, r2, lsr #2
20021f2a:	d905      	bls.n	20021f38 <DMA_AllocChannel+0x40>
20021f2c:	e7fe      	b.n	20021f2c <DMA_AllocChannel+0x34>
20021f2e:	2002      	movs	r0, #2
20021f30:	f8df c0ac 	ldr.w	ip, [pc, #172]	@ 20021fe0 <DMA_AllocChannel+0xe8>
20021f34:	4b28      	ldr	r3, [pc, #160]	@ (20021fd8 <DMA_AllocChannel+0xe0>)
20021f36:	e7ef      	b.n	20021f18 <DMA_AllocChannel+0x20>
20021f38:	eb03 02c5 	add.w	r2, r3, r5, lsl #3
20021f3c:	f892 e004 	ldrb.w	lr, [r2, #4]
20021f40:	f1be 0f00 	cmp.w	lr, #0
20021f44:	d038      	beq.n	20021fb8 <DMA_AllocChannel+0xc0>
20021f46:	f853 2035 	ldr.w	r2, [r3, r5, lsl #3]
20021f4a:	42a2      	cmp	r2, r4
20021f4c:	d103      	bne.n	20021f56 <DMA_AllocChannel+0x5e>
20021f4e:	f386 8810 	msr	PRIMASK, r6
20021f52:	2002      	movs	r0, #2
20021f54:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20021f56:	2200      	movs	r2, #0
20021f58:	791d      	ldrb	r5, [r3, #4]
20021f5a:	bb3d      	cbnz	r5, 20021fac <DMA_AllocChannel+0xb4>
20021f5c:	2501      	movs	r5, #1
20021f5e:	711d      	strb	r5, [r3, #4]
20021f60:	b119      	cbz	r1, 20021f6a <DMA_AllocChannel+0x72>
20021f62:	6819      	ldr	r1, [r3, #0]
20021f64:	1b09      	subs	r1, r1, r4
20021f66:	bf18      	it	ne
20021f68:	2101      	movne	r1, #1
20021f6a:	601c      	str	r4, [r3, #0]
20021f6c:	2314      	movs	r3, #20
20021f6e:	fb03 c302 	mla	r3, r3, r2, ip
20021f72:	6023      	str	r3, [r4, #0]
20021f74:	0093      	lsls	r3, r2, #2
20021f76:	6523      	str	r3, [r4, #80]	@ 0x50
20021f78:	6d63      	ldr	r3, [r4, #84]	@ 0x54
20021f7a:	4410      	add	r0, r2
20021f7c:	f362 031e 	bfi	r3, r2, #0, #31
20021f80:	b245      	sxtb	r5, r0
20021f82:	6563      	str	r3, [r4, #84]	@ 0x54
20021f84:	f386 8810 	msr	PRIMASK, r6
20021f88:	b111      	cbz	r1, 20021f90 <DMA_AllocChannel+0x98>
20021f8a:	4620      	mov	r0, r4
20021f8c:	f7ff fefd 	bl	20021d8a <DMA_Init>
20021f90:	6aa3      	ldr	r3, [r4, #40]	@ 0x28
20021f92:	f105 4260 	add.w	r2, r5, #3758096384	@ 0xe0000000
20021f96:	015b      	lsls	r3, r3, #5
20021f98:	b2db      	uxtb	r3, r3
20021f9a:	f502 4261 	add.w	r2, r2, #57600	@ 0xe100
20021f9e:	4628      	mov	r0, r5
20021fa0:	f882 3300 	strb.w	r3, [r2, #768]	@ 0x300
20021fa4:	f7ff fe58 	bl	20021c58 <HAL_NVIC_EnableIRQ>
20021fa8:	2000      	movs	r0, #0
20021faa:	e7d3      	b.n	20021f54 <DMA_AllocChannel+0x5c>
20021fac:	3201      	adds	r2, #1
20021fae:	2a08      	cmp	r2, #8
20021fb0:	f103 0308 	add.w	r3, r3, #8
20021fb4:	d1d0      	bne.n	20021f58 <DMA_AllocChannel+0x60>
20021fb6:	e7ca      	b.n	20021f4e <DMA_AllocChannel+0x56>
20021fb8:	7117      	strb	r7, [r2, #4]
20021fba:	b119      	cbz	r1, 20021fc4 <DMA_AllocChannel+0xcc>
20021fbc:	6811      	ldr	r1, [r2, #0]
20021fbe:	1b09      	subs	r1, r1, r4
20021fc0:	bf18      	it	ne
20021fc2:	2101      	movne	r1, #1
20021fc4:	4405      	add	r5, r0
20021fc6:	6014      	str	r4, [r2, #0]
20021fc8:	b26d      	sxtb	r5, r5
20021fca:	e7db      	b.n	20021f84 <DMA_AllocChannel+0x8c>
20021fcc:	aff7eff8 	.word	0xaff7eff8
20021fd0:	bfffeff8 	.word	0xbfffeff8
20021fd4:	2004ca5c 	.word	0x2004ca5c
20021fd8:	2004ca1c 	.word	0x2004ca1c
20021fdc:	50081008 	.word	0x50081008
20021fe0:	40001008 	.word	0x40001008

20021fe4 <HAL_DMA_Init>:
20021fe4:	b538      	push	{r3, r4, r5, lr}
20021fe6:	4604      	mov	r4, r0
20021fe8:	2800      	cmp	r0, #0
20021fea:	d05b      	beq.n	200220a4 <HAL_DMA_Init+0xc0>
20021fec:	6883      	ldr	r3, [r0, #8]
20021fee:	f033 0210 	bics.w	r2, r3, #16
20021ff2:	d003      	beq.n	20021ffc <HAL_DMA_Init+0x18>
20021ff4:	f5b3 4f80 	cmp.w	r3, #16384	@ 0x4000
20021ff8:	d000      	beq.n	20021ffc <HAL_DMA_Init+0x18>
20021ffa:	e7fe      	b.n	20021ffa <HAL_DMA_Init+0x16>
20021ffc:	68e3      	ldr	r3, [r4, #12]
20021ffe:	f033 0340 	bics.w	r3, r3, #64	@ 0x40
20022002:	d000      	beq.n	20022006 <HAL_DMA_Init+0x22>
20022004:	e7fe      	b.n	20022004 <HAL_DMA_Init+0x20>
20022006:	6923      	ldr	r3, [r4, #16]
20022008:	f033 0380 	bics.w	r3, r3, #128	@ 0x80
2002200c:	d000      	beq.n	20022010 <HAL_DMA_Init+0x2c>
2002200e:	e7fe      	b.n	2002200e <HAL_DMA_Init+0x2a>
20022010:	6963      	ldr	r3, [r4, #20]
20022012:	f433 7280 	bics.w	r2, r3, #256	@ 0x100
20022016:	d003      	beq.n	20022020 <HAL_DMA_Init+0x3c>
20022018:	f5b3 7f00 	cmp.w	r3, #512	@ 0x200
2002201c:	d000      	beq.n	20022020 <HAL_DMA_Init+0x3c>
2002201e:	e7fe      	b.n	2002201e <HAL_DMA_Init+0x3a>
20022020:	69a3      	ldr	r3, [r4, #24]
20022022:	f433 6280 	bics.w	r2, r3, #1024	@ 0x400
20022026:	d003      	beq.n	20022030 <HAL_DMA_Init+0x4c>
20022028:	f5b3 6f00 	cmp.w	r3, #2048	@ 0x800
2002202c:	d000      	beq.n	20022030 <HAL_DMA_Init+0x4c>
2002202e:	e7fe      	b.n	2002202e <HAL_DMA_Init+0x4a>
20022030:	69e3      	ldr	r3, [r4, #28]
20022032:	f033 0320 	bics.w	r3, r3, #32
20022036:	d000      	beq.n	2002203a <HAL_DMA_Init+0x56>
20022038:	e7fe      	b.n	20022038 <HAL_DMA_Init+0x54>
2002203a:	6a23      	ldr	r3, [r4, #32]
2002203c:	f433 5240 	bics.w	r2, r3, #12288	@ 0x3000
20022040:	d000      	beq.n	20022044 <HAL_DMA_Init+0x60>
20022042:	e7fe      	b.n	20022042 <HAL_DMA_Init+0x5e>
20022044:	6863      	ldr	r3, [r4, #4]
20022046:	2b58      	cmp	r3, #88	@ 0x58
20022048:	d900      	bls.n	2002204c <HAL_DMA_Init+0x68>
2002204a:	e7fe      	b.n	2002204a <HAL_DMA_Init+0x66>
2002204c:	6821      	ldr	r1, [r4, #0]
2002204e:	4b17      	ldr	r3, [pc, #92]	@ (200220ac <HAL_DMA_Init+0xc8>)
20022050:	440b      	add	r3, r1
20022052:	2b8c      	cmp	r3, #140	@ 0x8c
20022054:	d81a      	bhi.n	2002208c <HAL_DMA_Init+0xa8>
20022056:	2214      	movs	r2, #20
20022058:	fbb3 f3f2 	udiv	r3, r3, r2
2002205c:	2201      	movs	r2, #1
2002205e:	4914      	ldr	r1, [pc, #80]	@ (200220b0 <HAL_DMA_Init+0xcc>)
20022060:	0098      	lsls	r0, r3, #2
20022062:	f023 4300 	bic.w	r3, r3, #2147483648	@ 0x80000000
20022066:	ea43 73c2 	orr.w	r3, r3, r2, lsl #31
2002206a:	e9c4 1013 	strd	r1, r0, [r4, #76]	@ 0x4c
2002206e:	6563      	str	r3, [r4, #84]	@ 0x54
20022070:	2100      	movs	r1, #0
20022072:	4620      	mov	r0, r4
20022074:	f7ff ff40 	bl	20021ef8 <DMA_AllocChannel>
20022078:	4605      	mov	r5, r0
2002207a:	b9a8      	cbnz	r0, 200220a8 <HAL_DMA_Init+0xc4>
2002207c:	4620      	mov	r0, r4
2002207e:	f7ff fe84 	bl	20021d8a <DMA_Init>
20022082:	4620      	mov	r0, r4
20022084:	f7ff fe36 	bl	20021cf4 <DMA_FreeChannel.isra.0>
20022088:	4628      	mov	r0, r5
2002208a:	bd38      	pop	{r3, r4, r5, pc}
2002208c:	4b09      	ldr	r3, [pc, #36]	@ (200220b4 <HAL_DMA_Init+0xd0>)
2002208e:	440b      	add	r3, r1
20022090:	2b8c      	cmp	r3, #140	@ 0x8c
20022092:	d807      	bhi.n	200220a4 <HAL_DMA_Init+0xc0>
20022094:	2114      	movs	r1, #20
20022096:	fbb3 f3f1 	udiv	r3, r3, r1
2002209a:	4907      	ldr	r1, [pc, #28]	@ (200220b8 <HAL_DMA_Init+0xd4>)
2002209c:	0098      	lsls	r0, r3, #2
2002209e:	f023 4300 	bic.w	r3, r3, #2147483648	@ 0x80000000
200220a2:	e7e0      	b.n	20022066 <HAL_DMA_Init+0x82>
200220a4:	2501      	movs	r5, #1
200220a6:	e7ef      	b.n	20022088 <HAL_DMA_Init+0xa4>
200220a8:	2502      	movs	r5, #2
200220aa:	e7ed      	b.n	20022088 <HAL_DMA_Init+0xa4>
200220ac:	aff7eff8 	.word	0xaff7eff8
200220b0:	50081000 	.word	0x50081000
200220b4:	bfffeff8 	.word	0xbfffeff8
200220b8:	40001000 	.word	0x40001000

200220bc <HAL_DMA_DeInit>:
200220bc:	b570      	push	{r4, r5, r6, lr}
200220be:	4604      	mov	r4, r0
200220c0:	2800      	cmp	r0, #0
200220c2:	d060      	beq.n	20022186 <HAL_DMA_DeInit+0xca>
200220c4:	6802      	ldr	r2, [r0, #0]
200220c6:	4b31      	ldr	r3, [pc, #196]	@ (2002218c <HAL_DMA_DeInit+0xd0>)
200220c8:	4413      	add	r3, r2
200220ca:	2b8c      	cmp	r3, #140	@ 0x8c
200220cc:	d813      	bhi.n	200220f6 <HAL_DMA_DeInit+0x3a>
200220ce:	2214      	movs	r2, #20
200220d0:	fbb3 f3f2 	udiv	r3, r3, r2
200220d4:	009b      	lsls	r3, r3, #2
200220d6:	6503      	str	r3, [r0, #80]	@ 0x50
200220d8:	4b2d      	ldr	r3, [pc, #180]	@ (20022190 <HAL_DMA_DeInit+0xd4>)
200220da:	64e3      	str	r3, [r4, #76]	@ 0x4c
200220dc:	f3ef 8510 	mrs	r5, PRIMASK
200220e0:	2601      	movs	r6, #1
200220e2:	f386 8810 	msr	PRIMASK, r6
200220e6:	4620      	mov	r0, r4
200220e8:	f7ff fdd8 	bl	20021c9c <DMA_IsChannelOwner>
200220ec:	b970      	cbnz	r0, 2002210c <HAL_DMA_DeInit+0x50>
200220ee:	f385 8810 	msr	PRIMASK, r5
200220f2:	2000      	movs	r0, #0
200220f4:	bd70      	pop	{r4, r5, r6, pc}
200220f6:	4b27      	ldr	r3, [pc, #156]	@ (20022194 <HAL_DMA_DeInit+0xd8>)
200220f8:	4413      	add	r3, r2
200220fa:	2b8c      	cmp	r3, #140	@ 0x8c
200220fc:	d8ee      	bhi.n	200220dc <HAL_DMA_DeInit+0x20>
200220fe:	2214      	movs	r2, #20
20022100:	fbb3 f3f2 	udiv	r3, r3, r2
20022104:	009b      	lsls	r3, r3, #2
20022106:	6503      	str	r3, [r0, #80]	@ 0x50
20022108:	4b23      	ldr	r3, [pc, #140]	@ (20022198 <HAL_DMA_DeInit+0xdc>)
2002210a:	e7e6      	b.n	200220da <HAL_DMA_DeInit+0x1e>
2002210c:	6822      	ldr	r2, [r4, #0]
2002210e:	6813      	ldr	r3, [r2, #0]
20022110:	f023 0301 	bic.w	r3, r3, #1
20022114:	6013      	str	r3, [r2, #0]
20022116:	2200      	movs	r2, #0
20022118:	6823      	ldr	r3, [r4, #0]
2002211a:	601a      	str	r2, [r3, #0]
2002211c:	e9d4 2313 	ldrd	r2, r3, [r4, #76]	@ 0x4c
20022120:	f003 031c 	and.w	r3, r3, #28
20022124:	409e      	lsls	r6, r3
20022126:	6056      	str	r6, [r2, #4]
20022128:	6d23      	ldr	r3, [r4, #80]	@ 0x50
2002212a:	6ce1      	ldr	r1, [r4, #76]	@ 0x4c
2002212c:	2b0f      	cmp	r3, #15
2002212e:	ea4f 0293 	mov.w	r2, r3, lsr #2
20022132:	d81b      	bhi.n	2002216c <HAL_DMA_DeInit+0xb0>
20022134:	203f      	movs	r0, #63	@ 0x3f
20022136:	005b      	lsls	r3, r3, #1
20022138:	f8d1 20a8 	ldr.w	r2, [r1, #168]	@ 0xa8
2002213c:	f003 0338 	and.w	r3, r3, #56	@ 0x38
20022140:	fa00 f303 	lsl.w	r3, r0, r3
20022144:	ea22 0303 	bic.w	r3, r2, r3
20022148:	f8c1 30a8 	str.w	r3, [r1, #168]	@ 0xa8
2002214c:	4620      	mov	r0, r4
2002214e:	f7ff fdd1 	bl	20021cf4 <DMA_FreeChannel.isra.0>
20022152:	f385 8810 	msr	PRIMASK, r5
20022156:	2300      	movs	r3, #0
20022158:	64a3      	str	r3, [r4, #72]	@ 0x48
2002215a:	e9c4 330e 	strd	r3, r3, [r4, #56]	@ 0x38
2002215e:	e9c4 3310 	strd	r3, r3, [r4, #64]	@ 0x40
20022162:	f884 3031 	strb.w	r3, [r4, #49]	@ 0x31
20022166:	f884 3030 	strb.w	r3, [r4, #48]	@ 0x30
2002216a:	e7c2      	b.n	200220f2 <HAL_DMA_DeInit+0x36>
2002216c:	f002 0303 	and.w	r3, r2, #3
20022170:	223f      	movs	r2, #63	@ 0x3f
20022172:	f8d1 00ac 	ldr.w	r0, [r1, #172]	@ 0xac
20022176:	00db      	lsls	r3, r3, #3
20022178:	fa02 f303 	lsl.w	r3, r2, r3
2002217c:	ea20 0303 	bic.w	r3, r0, r3
20022180:	f8c1 30ac 	str.w	r3, [r1, #172]	@ 0xac
20022184:	e7e2      	b.n	2002214c <HAL_DMA_DeInit+0x90>
20022186:	2001      	movs	r0, #1
20022188:	e7b4      	b.n	200220f4 <HAL_DMA_DeInit+0x38>
2002218a:	bf00      	nop
2002218c:	aff7eff8 	.word	0xaff7eff8
20022190:	50081000 	.word	0x50081000
20022194:	bfffeff8 	.word	0xbfffeff8
20022198:	40001000 	.word	0x40001000

2002219c <HAL_DMA_PollForTransfer>:
2002219c:	e92d 4ff8 	stmdb	sp!, {r3, r4, r5, r6, r7, r8, r9, sl, fp, lr}
200221a0:	f890 3031 	ldrb.w	r3, [r0, #49]	@ 0x31
200221a4:	4617      	mov	r7, r2
200221a6:	2b02      	cmp	r3, #2
200221a8:	4604      	mov	r4, r0
200221aa:	4688      	mov	r8, r1
200221ac:	b2da      	uxtb	r2, r3
200221ae:	d005      	beq.n	200221bc <HAL_DMA_PollForTransfer+0x20>
200221b0:	2304      	movs	r3, #4
200221b2:	6483      	str	r3, [r0, #72]	@ 0x48
200221b4:	2300      	movs	r3, #0
200221b6:	f884 3030 	strb.w	r3, [r4, #48]	@ 0x30
200221ba:	e006      	b.n	200221ca <HAL_DMA_PollForTransfer+0x2e>
200221bc:	6803      	ldr	r3, [r0, #0]
200221be:	681b      	ldr	r3, [r3, #0]
200221c0:	0699      	lsls	r1, r3, #26
200221c2:	d505      	bpl.n	200221d0 <HAL_DMA_PollForTransfer+0x34>
200221c4:	f44f 7380 	mov.w	r3, #256	@ 0x100
200221c8:	6483      	str	r3, [r0, #72]	@ 0x48
200221ca:	2001      	movs	r0, #1
200221cc:	e8bd 8ff8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, r8, r9, sl, fp, pc}
200221d0:	6d05      	ldr	r5, [r0, #80]	@ 0x50
200221d2:	f005 051c 	and.w	r5, r5, #28
200221d6:	f1b8 0f00 	cmp.w	r8, #0
200221da:	d12f      	bne.n	2002223c <HAL_DMA_PollForTransfer+0xa0>
200221dc:	fa02 f505 	lsl.w	r5, r2, r5
200221e0:	f7ff fbf6 	bl	200219d0 <HAL_GetTick>
200221e4:	f04f 0a08 	mov.w	sl, #8
200221e8:	4681      	mov	r9, r0
200221ea:	e9d4 6313 	ldrd	r6, r3, [r4, #76]	@ 0x4c
200221ee:	f003 031c 	and.w	r3, r3, #28
200221f2:	fa0a f103 	lsl.w	r1, sl, r3
200221f6:	6832      	ldr	r2, [r6, #0]
200221f8:	ea12 0b05 	ands.w	fp, r2, r5
200221fc:	d022      	beq.n	20022244 <HAL_DMA_PollForTransfer+0xa8>
200221fe:	f1b8 0f00 	cmp.w	r8, #0
20022202:	d142      	bne.n	2002228a <HAL_DMA_PollForTransfer+0xee>
20022204:	2202      	movs	r2, #2
20022206:	fa02 f303 	lsl.w	r3, r2, r3
2002220a:	6073      	str	r3, [r6, #4]
2002220c:	f994 3057 	ldrsb.w	r3, [r4, #87]	@ 0x57
20022210:	2b00      	cmp	r3, #0
20022212:	da07      	bge.n	20022224 <HAL_DMA_PollForTransfer+0x88>
20022214:	6d63      	ldr	r3, [r4, #84]	@ 0x54
20022216:	6ce1      	ldr	r1, [r4, #76]	@ 0x4c
20022218:	f3c3 021e 	ubfx	r2, r3, #0, #31
2002221c:	2301      	movs	r3, #1
2002221e:	4093      	lsls	r3, r2
20022220:	f8c1 30d8 	str.w	r3, [r1, #216]	@ 0xd8
20022224:	6da3      	ldr	r3, [r4, #88]	@ 0x58
20022226:	b92b      	cbnz	r3, 20022234 <HAL_DMA_PollForTransfer+0x98>
20022228:	4620      	mov	r0, r4
2002222a:	f7ff fd63 	bl	20021cf4 <DMA_FreeChannel.isra.0>
2002222e:	2301      	movs	r3, #1
20022230:	f884 3031 	strb.w	r3, [r4, #49]	@ 0x31
20022234:	2000      	movs	r0, #0
20022236:	f884 0030 	strb.w	r0, [r4, #48]	@ 0x30
2002223a:	e7c7      	b.n	200221cc <HAL_DMA_PollForTransfer+0x30>
2002223c:	2304      	movs	r3, #4
2002223e:	fa03 f505 	lsl.w	r5, r3, r5
20022242:	e7cd      	b.n	200221e0 <HAL_DMA_PollForTransfer+0x44>
20022244:	6832      	ldr	r2, [r6, #0]
20022246:	4211      	tst	r1, r2
20022248:	d00c      	beq.n	20022264 <HAL_DMA_PollForTransfer+0xc8>
2002224a:	2501      	movs	r5, #1
2002224c:	fa05 f303 	lsl.w	r3, r5, r3
20022250:	6073      	str	r3, [r6, #4]
20022252:	4620      	mov	r0, r4
20022254:	64a5      	str	r5, [r4, #72]	@ 0x48
20022256:	f7ff fd4d 	bl	20021cf4 <DMA_FreeChannel.isra.0>
2002225a:	f884 5031 	strb.w	r5, [r4, #49]	@ 0x31
2002225e:	f884 b030 	strb.w	fp, [r4, #48]	@ 0x30
20022262:	e7b2      	b.n	200221ca <HAL_DMA_PollForTransfer+0x2e>
20022264:	1c7a      	adds	r2, r7, #1
20022266:	d0c6      	beq.n	200221f6 <HAL_DMA_PollForTransfer+0x5a>
20022268:	f7ff fbb2 	bl	200219d0 <HAL_GetTick>
2002226c:	eba0 0009 	sub.w	r0, r0, r9
20022270:	42b8      	cmp	r0, r7
20022272:	d801      	bhi.n	20022278 <HAL_DMA_PollForTransfer+0xdc>
20022274:	2f00      	cmp	r7, #0
20022276:	d1b8      	bne.n	200221ea <HAL_DMA_PollForTransfer+0x4e>
20022278:	2320      	movs	r3, #32
2002227a:	4620      	mov	r0, r4
2002227c:	64a3      	str	r3, [r4, #72]	@ 0x48
2002227e:	f7ff fd39 	bl	20021cf4 <DMA_FreeChannel.isra.0>
20022282:	2301      	movs	r3, #1
20022284:	f884 3031 	strb.w	r3, [r4, #49]	@ 0x31
20022288:	e794      	b.n	200221b4 <HAL_DMA_PollForTransfer+0x18>
2002228a:	2204      	movs	r2, #4
2002228c:	fa02 f303 	lsl.w	r3, r2, r3
20022290:	6073      	str	r3, [r6, #4]
20022292:	e7cf      	b.n	20022234 <HAL_DMA_PollForTransfer+0x98>

20022294 <DMA_Remap>:
20022294:	b530      	push	{r4, r5, lr}
20022296:	4b15      	ldr	r3, [pc, #84]	@ (200222ec <DMA_Remap+0x58>)
20022298:	6cc4      	ldr	r4, [r0, #76]	@ 0x4c
2002229a:	429c      	cmp	r4, r3
2002229c:	d11b      	bne.n	200222d6 <DMA_Remap+0x42>
2002229e:	6883      	ldr	r3, [r0, #8]
200222a0:	2b10      	cmp	r3, #16
200222a2:	d002      	beq.n	200222aa <DMA_Remap+0x16>
200222a4:	f5b3 4f80 	cmp.w	r3, #16384	@ 0x4000
200222a8:	d108      	bne.n	200222bc <DMA_Remap+0x28>
200222aa:	680b      	ldr	r3, [r1, #0]
200222ac:	4c10      	ldr	r4, [pc, #64]	@ (200222f0 <DMA_Remap+0x5c>)
200222ae:	f103 4560 	add.w	r5, r3, #3758096384	@ 0xe0000000
200222b2:	42a5      	cmp	r5, r4
200222b4:	bf98      	it	ls
200222b6:	f103 6320 	addls.w	r3, r3, #167772160	@ 0xa000000
200222ba:	600b      	str	r3, [r1, #0]
200222bc:	6883      	ldr	r3, [r0, #8]
200222be:	f433 4380 	bics.w	r3, r3, #16384	@ 0x4000
200222c2:	d108      	bne.n	200222d6 <DMA_Remap+0x42>
200222c4:	6813      	ldr	r3, [r2, #0]
200222c6:	480a      	ldr	r0, [pc, #40]	@ (200222f0 <DMA_Remap+0x5c>)
200222c8:	f103 4460 	add.w	r4, r3, #3758096384	@ 0xe0000000
200222cc:	4284      	cmp	r4, r0
200222ce:	bf98      	it	ls
200222d0:	f103 6320 	addls.w	r3, r3, #167772160	@ 0xa000000
200222d4:	6013      	str	r3, [r2, #0]
200222d6:	680b      	ldr	r3, [r1, #0]
200222d8:	f103 4270 	add.w	r2, r3, #4026531840	@ 0xf0000000
200222dc:	f1b2 5f80 	cmp.w	r2, #268435456	@ 0x10000000
200222e0:	bf3c      	itt	cc
200222e2:	f103 43a0 	addcc.w	r3, r3, #1342177280	@ 0x50000000
200222e6:	600b      	strcc	r3, [r1, #0]
200222e8:	bd30      	pop	{r4, r5, pc}
200222ea:	bf00      	nop
200222ec:	40001000 	.word	0x40001000
200222f0:	0007fffe 	.word	0x0007fffe

200222f4 <DMA_Start>:
200222f4:	e92d 41f3 	stmdb	sp!, {r0, r1, r4, r5, r6, r7, r8, lr}
200222f8:	f64f 75ff 	movw	r5, #65535	@ 0xffff
200222fc:	4a31      	ldr	r2, [pc, #196]	@ (200223c4 <DMA_Start+0xd0>)
200222fe:	4e32      	ldr	r6, [pc, #200]	@ (200223c8 <DMA_Start+0xd4>)
20022300:	460f      	mov	r7, r1
20022302:	6cc1      	ldr	r1, [r0, #76]	@ 0x4c
20022304:	6d83      	ldr	r3, [r0, #88]	@ 0x58
20022306:	4291      	cmp	r1, r2
20022308:	bf18      	it	ne
2002230a:	4635      	movne	r5, r6
2002230c:	429d      	cmp	r5, r3
2002230e:	bf28      	it	cs
20022310:	461d      	movcs	r5, r3
20022312:	6802      	ldr	r2, [r0, #0]
20022314:	1b5b      	subs	r3, r3, r5
20022316:	6583      	str	r3, [r0, #88]	@ 0x58
20022318:	6605      	str	r5, [r0, #96]	@ 0x60
2002231a:	6813      	ldr	r3, [r2, #0]
2002231c:	f890 606e 	ldrb.w	r6, [r0, #110]	@ 0x6e
20022320:	f023 0301 	bic.w	r3, r3, #1
20022324:	f890 806f 	ldrb.w	r8, [r0, #111]	@ 0x6f
20022328:	6013      	str	r3, [r2, #0]
2002232a:	e9d0 2319 	ldrd	r2, r3, [r0, #100]	@ 0x64
2002232e:	e9cd 2300 	strd	r2, r3, [sp]
20022332:	e9d0 2313 	ldrd	r2, r3, [r0, #76]	@ 0x4c
20022336:	f003 011c 	and.w	r1, r3, #28
2002233a:	2301      	movs	r3, #1
2002233c:	4604      	mov	r4, r0
2002233e:	408b      	lsls	r3, r1
20022340:	6053      	str	r3, [r2, #4]
20022342:	6803      	ldr	r3, [r0, #0]
20022344:	4669      	mov	r1, sp
20022346:	605d      	str	r5, [r3, #4]
20022348:	aa01      	add	r2, sp, #4
2002234a:	f7ff ffa3 	bl	20022294 <DMA_Remap>
2002234e:	e9dd 0300 	ldrd	r0, r3, [sp]
20022352:	68a1      	ldr	r1, [r4, #8]
20022354:	6822      	ldr	r2, [r4, #0]
20022356:	2910      	cmp	r1, #16
20022358:	bf0b      	itete	eq
2002235a:	6093      	streq	r3, [r2, #8]
2002235c:	6090      	strne	r0, [r2, #8]
2002235e:	6823      	ldreq	r3, [r4, #0]
20022360:	6822      	ldrne	r2, [r4, #0]
20022362:	bf0c      	ite	eq
20022364:	60d8      	streq	r0, [r3, #12]
20022366:	60d3      	strne	r3, [r2, #12]
20022368:	fa05 f606 	lsl.w	r6, r5, r6
2002236c:	4631      	mov	r1, r6
2002236e:	6e60      	ldr	r0, [r4, #100]	@ 0x64
20022370:	f7ff fa58 	bl	20021824 <mpu_dcache_clean>
20022374:	f894 306c 	ldrb.w	r3, [r4, #108]	@ 0x6c
20022378:	b113      	cbz	r3, 20022380 <DMA_Start+0x8c>
2002237a:	6e63      	ldr	r3, [r4, #100]	@ 0x64
2002237c:	4433      	add	r3, r6
2002237e:	6663      	str	r3, [r4, #100]	@ 0x64
20022380:	f894 306d 	ldrb.w	r3, [r4, #109]	@ 0x6d
20022384:	b123      	cbz	r3, 20022390 <DMA_Start+0x9c>
20022386:	6ea3      	ldr	r3, [r4, #104]	@ 0x68
20022388:	fa05 f508 	lsl.w	r5, r5, r8
2002238c:	442b      	add	r3, r5
2002238e:	66a3      	str	r3, [r4, #104]	@ 0x68
20022390:	b137      	cbz	r7, 200223a0 <DMA_Start+0xac>
20022392:	6be2      	ldr	r2, [r4, #60]	@ 0x3c
20022394:	6823      	ldr	r3, [r4, #0]
20022396:	b15a      	cbz	r2, 200223b0 <DMA_Start+0xbc>
20022398:	681a      	ldr	r2, [r3, #0]
2002239a:	f042 020e 	orr.w	r2, r2, #14
2002239e:	601a      	str	r2, [r3, #0]
200223a0:	6822      	ldr	r2, [r4, #0]
200223a2:	6813      	ldr	r3, [r2, #0]
200223a4:	f043 0301 	orr.w	r3, r3, #1
200223a8:	6013      	str	r3, [r2, #0]
200223aa:	b002      	add	sp, #8
200223ac:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
200223b0:	681a      	ldr	r2, [r3, #0]
200223b2:	f022 0204 	bic.w	r2, r2, #4
200223b6:	601a      	str	r2, [r3, #0]
200223b8:	6822      	ldr	r2, [r4, #0]
200223ba:	6813      	ldr	r3, [r2, #0]
200223bc:	f043 030a 	orr.w	r3, r3, #10
200223c0:	6013      	str	r3, [r2, #0]
200223c2:	e7ed      	b.n	200223a0 <DMA_Start+0xac>
200223c4:	40001000 	.word	0x40001000
200223c8:	000fffff 	.word	0x000fffff

200223cc <HAL_DMA_Start>:
200223cc:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
200223ce:	461d      	mov	r5, r3
200223d0:	69c3      	ldr	r3, [r0, #28]
200223d2:	4604      	mov	r4, r0
200223d4:	2b20      	cmp	r3, #32
200223d6:	460f      	mov	r7, r1
200223d8:	4616      	mov	r6, r2
200223da:	d10b      	bne.n	200223f4 <HAL_DMA_Start+0x28>
200223dc:	b14d      	cbz	r5, 200223f2 <HAL_DMA_Start+0x26>
200223de:	f64f 73ff 	movw	r3, #65535	@ 0xffff
200223e2:	6cc1      	ldr	r1, [r0, #76]	@ 0x4c
200223e4:	4a1b      	ldr	r2, [pc, #108]	@ (20022454 <HAL_DMA_Start+0x88>)
200223e6:	481c      	ldr	r0, [pc, #112]	@ (20022458 <HAL_DMA_Start+0x8c>)
200223e8:	4291      	cmp	r1, r2
200223ea:	bf18      	it	ne
200223ec:	4603      	movne	r3, r0
200223ee:	42ab      	cmp	r3, r5
200223f0:	d800      	bhi.n	200223f4 <HAL_DMA_Start+0x28>
200223f2:	e7fe      	b.n	200223f2 <HAL_DMA_Start+0x26>
200223f4:	f894 3030 	ldrb.w	r3, [r4, #48]	@ 0x30
200223f8:	2b01      	cmp	r3, #1
200223fa:	d00e      	beq.n	2002241a <HAL_DMA_Start+0x4e>
200223fc:	2301      	movs	r3, #1
200223fe:	f884 3030 	strb.w	r3, [r4, #48]	@ 0x30
20022402:	f894 3031 	ldrb.w	r3, [r4, #49]	@ 0x31
20022406:	2b01      	cmp	r3, #1
20022408:	b2d9      	uxtb	r1, r3
2002240a:	d103      	bne.n	20022414 <HAL_DMA_Start+0x48>
2002240c:	4620      	mov	r0, r4
2002240e:	f7ff fd73 	bl	20021ef8 <DMA_AllocChannel>
20022412:	b120      	cbz	r0, 2002241e <HAL_DMA_Start+0x52>
20022414:	2300      	movs	r3, #0
20022416:	f884 3030 	strb.w	r3, [r4, #48]	@ 0x30
2002241a:	2002      	movs	r0, #2
2002241c:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
2002241e:	2302      	movs	r3, #2
20022420:	e9c4 5516 	strd	r5, r5, [r4, #88]	@ 0x58
20022424:	e9c4 7619 	strd	r7, r6, [r4, #100]	@ 0x64
20022428:	f884 3031 	strb.w	r3, [r4, #49]	@ 0x31
2002242c:	64a0      	str	r0, [r4, #72]	@ 0x48
2002242e:	6da0      	ldr	r0, [r4, #88]	@ 0x58
20022430:	2800      	cmp	r0, #0
20022432:	d0f3      	beq.n	2002241c <HAL_DMA_Start+0x50>
20022434:	2100      	movs	r1, #0
20022436:	4620      	mov	r0, r4
20022438:	f7ff ff5c 	bl	200222f4 <DMA_Start>
2002243c:	6da3      	ldr	r3, [r4, #88]	@ 0x58
2002243e:	2b00      	cmp	r3, #0
20022440:	d0f5      	beq.n	2002242e <HAL_DMA_Start+0x62>
20022442:	f44f 727a 	mov.w	r2, #1000	@ 0x3e8
20022446:	2100      	movs	r1, #0
20022448:	4620      	mov	r0, r4
2002244a:	f7ff fea7 	bl	2002219c <HAL_DMA_PollForTransfer>
2002244e:	2800      	cmp	r0, #0
20022450:	d0ed      	beq.n	2002242e <HAL_DMA_Start+0x62>
20022452:	e7e3      	b.n	2002241c <HAL_DMA_Start+0x50>
20022454:	40001000 	.word	0x40001000
20022458:	000fffff 	.word	0x000fffff

2002245c <HAL_EFUSE_Init>:
2002245c:	2000      	movs	r0, #0
2002245e:	4770      	bx	lr

20022460 <HAL_EFUSE_Read>:
20022460:	2a20      	cmp	r2, #32
20022462:	e92d 43f8 	stmdb	sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
20022466:	4607      	mov	r7, r0
20022468:	460c      	mov	r4, r1
2002246a:	4690      	mov	r8, r2
2002246c:	dc25      	bgt.n	200224ba <HAL_EFUSE_Read+0x5a>
2002246e:	f3c0 09c4 	ubfx	r9, r0, #3, #5
20022472:	eb09 0302 	add.w	r3, r9, r2
20022476:	2b20      	cmp	r3, #32
20022478:	dc1f      	bgt.n	200224ba <HAL_EFUSE_Read+0x5a>
2002247a:	f012 0f03 	tst.w	r2, #3
2002247e:	d11c      	bne.n	200224ba <HAL_EFUSE_Read+0x5a>
20022480:	f010 051f 	ands.w	r5, r0, #31
20022484:	d119      	bne.n	200224ba <HAL_EFUSE_Read+0x5a>
20022486:	2003      	movs	r0, #3
20022488:	f7ff f9c6 	bl	20021818 <pmu_ldo_inc>
2002248c:	4629      	mov	r1, r5
2002248e:	4e1d      	ldr	r6, [pc, #116]	@ (20022504 <HAL_EFUSE_Read+0xa4>)
20022490:	0a3f      	lsrs	r7, r7, #8
20022492:	00bb      	lsls	r3, r7, #2
20022494:	6033      	str	r3, [r6, #0]
20022496:	6833      	ldr	r3, [r6, #0]
20022498:	4a1b      	ldr	r2, [pc, #108]	@ (20022508 <HAL_EFUSE_Read+0xa8>)
2002249a:	f043 0301 	orr.w	r3, r3, #1
2002249e:	6033      	str	r3, [r6, #0]
200224a0:	68b3      	ldr	r3, [r6, #8]
200224a2:	07db      	lsls	r3, r3, #31
200224a4:	d401      	bmi.n	200224aa <HAL_EFUSE_Read+0x4a>
200224a6:	4291      	cmp	r1, r2
200224a8:	d10c      	bne.n	200224c4 <HAL_EFUSE_Read+0x64>
200224aa:	68b3      	ldr	r3, [r6, #8]
200224ac:	4291      	cmp	r1, r2
200224ae:	f043 0301 	orr.w	r3, r3, #1
200224b2:	60b3      	str	r3, [r6, #8]
200224b4:	d108      	bne.n	200224c8 <HAL_EFUSE_Read+0x68>
200224b6:	f7ff f9b1 	bl	2002181c <pmu_ldo_recover>
200224ba:	f04f 0800 	mov.w	r8, #0
200224be:	4640      	mov	r0, r8
200224c0:	e8bd 83f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
200224c4:	3101      	adds	r1, #1
200224c6:	e7eb      	b.n	200224a0 <HAL_EFUSE_Read+0x40>
200224c8:	4a10      	ldr	r2, [pc, #64]	@ (2002250c <HAL_EFUSE_Read+0xac>)
200224ca:	f009 031c 	and.w	r3, r9, #28
200224ce:	eb03 1347 	add.w	r3, r3, r7, lsl #5
200224d2:	f028 0103 	bic.w	r1, r8, #3
200224d6:	441a      	add	r2, r3
200224d8:	4421      	add	r1, r4
200224da:	428c      	cmp	r4, r1
200224dc:	d102      	bne.n	200224e4 <HAL_EFUSE_Read+0x84>
200224de:	f7ff f99d 	bl	2002181c <pmu_ldo_recover>
200224e2:	e7ec      	b.n	200224be <HAL_EFUSE_Read+0x5e>
200224e4:	f852 3b04 	ldr.w	r3, [r2], #4
200224e8:	3404      	adds	r4, #4
200224ea:	0a1d      	lsrs	r5, r3, #8
200224ec:	f804 3c04 	strb.w	r3, [r4, #-4]
200224f0:	f804 5c03 	strb.w	r5, [r4, #-3]
200224f4:	0c1d      	lsrs	r5, r3, #16
200224f6:	0e1b      	lsrs	r3, r3, #24
200224f8:	f804 5c02 	strb.w	r5, [r4, #-2]
200224fc:	f804 3c01 	strb.w	r3, [r4, #-1]
20022500:	e7eb      	b.n	200224da <HAL_EFUSE_Read+0x7a>
20022502:	bf00      	nop
20022504:	5000c000 	.word	0x5000c000
20022508:	00bb8000 	.word	0x00bb8000
2002250c:	5000c030 	.word	0x5000c030

20022510 <HAL_HPAON_EnableXT48>:
20022510:	4b04      	ldr	r3, [pc, #16]	@ (20022524 <HAL_HPAON_EnableXT48+0x14>)
20022512:	689a      	ldr	r2, [r3, #8]
20022514:	f042 0202 	orr.w	r2, r2, #2
20022518:	609a      	str	r2, [r3, #8]
2002251a:	689a      	ldr	r2, [r3, #8]
2002251c:	2a00      	cmp	r2, #0
2002251e:	dafc      	bge.n	2002251a <HAL_HPAON_EnableXT48+0xa>
20022520:	4770      	bx	lr
20022522:	bf00      	nop
20022524:	500c0000 	.word	0x500c0000

20022528 <HAL_HPAON_DisableXT48>:
20022528:	4a02      	ldr	r2, [pc, #8]	@ (20022534 <HAL_HPAON_DisableXT48+0xc>)
2002252a:	6893      	ldr	r3, [r2, #8]
2002252c:	f023 0302 	bic.w	r3, r3, #2
20022530:	6093      	str	r3, [r2, #8]
20022532:	4770      	bx	lr
20022534:	500c0000 	.word	0x500c0000

20022538 <HAL_QSPI_Init>:
20022538:	b510      	push	{r4, lr}
2002253a:	b1e8      	cbz	r0, 20022578 <HAL_QSPI_Init+0x40>
2002253c:	b1e1      	cbz	r1, 20022578 <HAL_QSPI_Init+0x40>
2002253e:	2300      	movs	r3, #0
20022540:	2201      	movs	r2, #1
20022542:	6043      	str	r3, [r0, #4]
20022544:	f880 202a 	strb.w	r2, [r0, #42]	@ 0x2a
20022548:	680c      	ldr	r4, [r1, #0]
2002254a:	6004      	str	r4, [r0, #0]
2002254c:	684a      	ldr	r2, [r1, #4]
2002254e:	f880 2028 	strb.w	r2, [r0, #40]	@ 0x28
20022552:	688a      	ldr	r2, [r1, #8]
20022554:	6102      	str	r2, [r0, #16]
20022556:	68ca      	ldr	r2, [r1, #12]
20022558:	0512      	lsls	r2, r2, #20
2002255a:	6142      	str	r2, [r0, #20]
2002255c:	22ff      	movs	r2, #255	@ 0xff
2002255e:	f8c4 208c 	str.w	r2, [r4, #140]	@ 0x8c
20022562:	f04f 2450 	mov.w	r4, #1342197760	@ 0x50005000
20022566:	6801      	ldr	r1, [r0, #0]
20022568:	f8c1 4080 	str.w	r4, [r1, #128]	@ 0x80
2002256c:	6801      	ldr	r1, [r0, #0]
2002256e:	620a      	str	r2, [r1, #32]
20022570:	6801      	ldr	r1, [r0, #0]
20022572:	4618      	mov	r0, r3
20022574:	644a      	str	r2, [r1, #68]	@ 0x44
20022576:	bd10      	pop	{r4, pc}
20022578:	2001      	movs	r0, #1
2002257a:	e7fc      	b.n	20022576 <HAL_QSPI_Init+0x3e>

2002257c <HAL_FLASH_SET_AHB_RCMD>:
2002257c:	b138      	cbz	r0, 2002258e <HAL_FLASH_SET_AHB_RCMD+0x12>
2002257e:	6802      	ldr	r2, [r0, #0]
20022580:	2000      	movs	r0, #0
20022582:	6c13      	ldr	r3, [r2, #64]	@ 0x40
20022584:	f023 03ff 	bic.w	r3, r3, #255	@ 0xff
20022588:	4319      	orrs	r1, r3
2002258a:	6411      	str	r1, [r2, #64]	@ 0x40
2002258c:	4770      	bx	lr
2002258e:	2001      	movs	r0, #1
20022590:	4770      	bx	lr

20022592 <HAL_FLASH_CFG_AHB_RCMD>:
20022592:	b570      	push	{r4, r5, r6, lr}
20022594:	b1c8      	cbz	r0, 200225ca <HAL_FLASH_CFG_AHB_RCMD+0x38>
20022596:	6805      	ldr	r5, [r0, #0]
20022598:	f99d 6018 	ldrsb.w	r6, [sp, #24]
2002259c:	f99d 001c 	ldrsb.w	r0, [sp, #28]
200225a0:	6cac      	ldr	r4, [r5, #72]	@ 0x48
200225a2:	ea40 00c6 	orr.w	r0, r0, r6, lsl #3
200225a6:	ea40 23c3 	orr.w	r3, r0, r3, lsl #11
200225aa:	f99d 0010 	ldrsb.w	r0, [sp, #16]
200225ae:	f36f 0414 	bfc	r4, #0, #21
200225b2:	ea43 2300 	orr.w	r3, r3, r0, lsl #8
200225b6:	f99d 0014 	ldrsb.w	r0, [sp, #20]
200225ba:	ea43 1380 	orr.w	r3, r3, r0, lsl #6
200225be:	ea43 3242 	orr.w	r2, r3, r2, lsl #13
200225c2:	ea42 4181 	orr.w	r1, r2, r1, lsl #18
200225c6:	4321      	orrs	r1, r4
200225c8:	64a9      	str	r1, [r5, #72]	@ 0x48
200225ca:	bd70      	pop	{r4, r5, r6, pc}

200225cc <HAL_FLASH_SET_AHB_WCMD>:
200225cc:	b140      	cbz	r0, 200225e0 <HAL_FLASH_SET_AHB_WCMD+0x14>
200225ce:	6802      	ldr	r2, [r0, #0]
200225d0:	2000      	movs	r0, #0
200225d2:	6c13      	ldr	r3, [r2, #64]	@ 0x40
200225d4:	f423 437f 	bic.w	r3, r3, #65280	@ 0xff00
200225d8:	ea43 2101 	orr.w	r1, r3, r1, lsl #8
200225dc:	6411      	str	r1, [r2, #64]	@ 0x40
200225de:	4770      	bx	lr
200225e0:	2001      	movs	r0, #1
200225e2:	4770      	bx	lr

200225e4 <HAL_FLASH_CFG_AHB_WCMD>:
200225e4:	b570      	push	{r4, r5, r6, lr}
200225e6:	b1c8      	cbz	r0, 2002261c <HAL_FLASH_CFG_AHB_WCMD+0x38>
200225e8:	6805      	ldr	r5, [r0, #0]
200225ea:	f99d 6018 	ldrsb.w	r6, [sp, #24]
200225ee:	f99d 001c 	ldrsb.w	r0, [sp, #28]
200225f2:	6d2c      	ldr	r4, [r5, #80]	@ 0x50
200225f4:	ea40 00c6 	orr.w	r0, r0, r6, lsl #3
200225f8:	ea40 23c3 	orr.w	r3, r0, r3, lsl #11
200225fc:	f99d 0010 	ldrsb.w	r0, [sp, #16]
20022600:	f36f 0414 	bfc	r4, #0, #21
20022604:	ea43 2300 	orr.w	r3, r3, r0, lsl #8
20022608:	f99d 0014 	ldrsb.w	r0, [sp, #20]
2002260c:	ea43 1380 	orr.w	r3, r3, r0, lsl #6
20022610:	ea43 3242 	orr.w	r2, r3, r2, lsl #13
20022614:	ea42 4181 	orr.w	r1, r2, r1, lsl #18
20022618:	4321      	orrs	r1, r4
2002261a:	6529      	str	r1, [r5, #80]	@ 0x50
2002261c:	bd70      	pop	{r4, r5, r6, pc}

2002261e <HAL_FLASH_WRITE_WORD>:
2002261e:	b118      	cbz	r0, 20022628 <HAL_FLASH_WRITE_WORD+0xa>
20022620:	6803      	ldr	r3, [r0, #0]
20022622:	2000      	movs	r0, #0
20022624:	6059      	str	r1, [r3, #4]
20022626:	4770      	bx	lr
20022628:	2001      	movs	r0, #1
2002262a:	4770      	bx	lr

2002262c <HAL_FLASH_WRITE_DLEN>:
2002262c:	b130      	cbz	r0, 2002263c <HAL_FLASH_WRITE_DLEN+0x10>
2002262e:	6803      	ldr	r3, [r0, #0]
20022630:	3901      	subs	r1, #1
20022632:	f3c1 0113 	ubfx	r1, r1, #0, #20
20022636:	2000      	movs	r0, #0
20022638:	6259      	str	r1, [r3, #36]	@ 0x24
2002263a:	4770      	bx	lr
2002263c:	2001      	movs	r0, #1
2002263e:	4770      	bx	lr

20022640 <HAL_FLASH_WRITE_DLEN2>:
20022640:	b130      	cbz	r0, 20022650 <HAL_FLASH_WRITE_DLEN2+0x10>
20022642:	6803      	ldr	r3, [r0, #0]
20022644:	3901      	subs	r1, #1
20022646:	f3c1 0113 	ubfx	r1, r1, #0, #20
2002264a:	2000      	movs	r0, #0
2002264c:	6399      	str	r1, [r3, #56]	@ 0x38
2002264e:	4770      	bx	lr
20022650:	2001      	movs	r0, #1
20022652:	4770      	bx	lr

20022654 <HAL_FLASH_WRITE_ABYTE>:
20022654:	b108      	cbz	r0, 2002265a <HAL_FLASH_WRITE_ABYTE+0x6>
20022656:	6803      	ldr	r3, [r0, #0]
20022658:	6219      	str	r1, [r3, #32]
2002265a:	4770      	bx	lr

2002265c <HAL_FLASH_IS_CMD_DONE>:
2002265c:	b118      	cbz	r0, 20022666 <HAL_FLASH_IS_CMD_DONE+0xa>
2002265e:	6803      	ldr	r3, [r0, #0]
20022660:	6918      	ldr	r0, [r3, #16]
20022662:	f000 0001 	and.w	r0, r0, #1
20022666:	4770      	bx	lr

20022668 <HAL_FLASH_CLR_CMD_DONE>:
20022668:	b120      	cbz	r0, 20022674 <HAL_FLASH_CLR_CMD_DONE+0xc>
2002266a:	6802      	ldr	r2, [r0, #0]
2002266c:	6953      	ldr	r3, [r2, #20]
2002266e:	f043 0301 	orr.w	r3, r3, #1
20022672:	6153      	str	r3, [r2, #20]
20022674:	4770      	bx	lr

20022676 <HAL_FLASH_SET_CMD>:
20022676:	b538      	push	{r3, r4, r5, lr}
20022678:	460d      	mov	r5, r1
2002267a:	4604      	mov	r4, r0
2002267c:	b1a8      	cbz	r0, 200226aa <HAL_FLASH_SET_CMD+0x34>
2002267e:	6803      	ldr	r3, [r0, #0]
20022680:	61da      	str	r2, [r3, #28]
20022682:	6b43      	ldr	r3, [r0, #52]	@ 0x34
20022684:	b10b      	cbz	r3, 2002268a <HAL_FLASH_SET_CMD+0x14>
20022686:	2001      	movs	r0, #1
20022688:	4798      	blx	r3
2002268a:	6823      	ldr	r3, [r4, #0]
2002268c:	619d      	str	r5, [r3, #24]
2002268e:	4620      	mov	r0, r4
20022690:	f7ff ffe4 	bl	2002265c <HAL_FLASH_IS_CMD_DONE>
20022694:	2800      	cmp	r0, #0
20022696:	d0fa      	beq.n	2002268e <HAL_FLASH_SET_CMD+0x18>
20022698:	4620      	mov	r0, r4
2002269a:	f7ff ffe5 	bl	20022668 <HAL_FLASH_CLR_CMD_DONE>
2002269e:	6b63      	ldr	r3, [r4, #52]	@ 0x34
200226a0:	b10b      	cbz	r3, 200226a6 <HAL_FLASH_SET_CMD+0x30>
200226a2:	2000      	movs	r0, #0
200226a4:	4798      	blx	r3
200226a6:	2000      	movs	r0, #0
200226a8:	bd38      	pop	{r3, r4, r5, pc}
200226aa:	2001      	movs	r0, #1
200226ac:	e7fc      	b.n	200226a8 <HAL_FLASH_SET_CMD+0x32>

200226ae <HAL_FLASH_CLR_STATUS>:
200226ae:	b118      	cbz	r0, 200226b8 <HAL_FLASH_CLR_STATUS+0xa>
200226b0:	6802      	ldr	r2, [r0, #0]
200226b2:	6953      	ldr	r3, [r2, #20]
200226b4:	4319      	orrs	r1, r3
200226b6:	6151      	str	r1, [r2, #20]
200226b8:	4770      	bx	lr

200226ba <HAL_FLASH_STATUS_MATCH>:
200226ba:	b118      	cbz	r0, 200226c4 <HAL_FLASH_STATUS_MATCH+0xa>
200226bc:	6803      	ldr	r3, [r0, #0]
200226be:	6918      	ldr	r0, [r3, #16]
200226c0:	f3c0 00c0 	ubfx	r0, r0, #3, #1
200226c4:	4770      	bx	lr

200226c6 <HAL_FLASH_IS_PROG_DONE>:
200226c6:	b128      	cbz	r0, 200226d4 <HAL_FLASH_IS_PROG_DONE+0xe>
200226c8:	6803      	ldr	r3, [r0, #0]
200226ca:	6858      	ldr	r0, [r3, #4]
200226cc:	43c0      	mvns	r0, r0
200226ce:	f000 0001 	and.w	r0, r0, #1
200226d2:	4770      	bx	lr
200226d4:	2001      	movs	r0, #1
200226d6:	4770      	bx	lr

200226d8 <HAL_FLASH_READ32>:
200226d8:	b108      	cbz	r0, 200226de <HAL_FLASH_READ32+0x6>
200226da:	6803      	ldr	r3, [r0, #0]
200226dc:	6858      	ldr	r0, [r3, #4]
200226de:	4770      	bx	lr

200226e0 <HAL_FLASH_SET_TXSLOT>:
200226e0:	b120      	cbz	r0, 200226ec <HAL_FLASH_SET_TXSLOT+0xc>
200226e2:	6802      	ldr	r2, [r0, #0]
200226e4:	6d53      	ldr	r3, [r2, #84]	@ 0x54
200226e6:	f361 238e 	bfi	r3, r1, #10, #5
200226ea:	6553      	str	r3, [r2, #84]	@ 0x54
200226ec:	4770      	bx	lr

200226ee <HAL_FLASH_SET_CLK_rom>:
200226ee:	b108      	cbz	r0, 200226f4 <HAL_FLASH_SET_CLK_rom+0x6>
200226f0:	6803      	ldr	r3, [r0, #0]
200226f2:	60d9      	str	r1, [r3, #12]
200226f4:	4770      	bx	lr

200226f6 <HAL_FLASH_GET_DIV>:
200226f6:	b110      	cbz	r0, 200226fe <HAL_FLASH_GET_DIV+0x8>
200226f8:	6803      	ldr	r3, [r0, #0]
200226fa:	68d8      	ldr	r0, [r3, #12]
200226fc:	b2c0      	uxtb	r0, r0
200226fe:	4770      	bx	lr

20022700 <HAL_FLASH_MANUAL_CMD>:
20022700:	b570      	push	{r4, r5, r6, lr}
20022702:	b1e8      	cbz	r0, 20022740 <HAL_FLASH_MANUAL_CMD+0x40>
20022704:	6805      	ldr	r5, [r0, #0]
20022706:	f99d 601c 	ldrsb.w	r6, [sp, #28]
2002270a:	f99d 0020 	ldrsb.w	r0, [sp, #32]
2002270e:	6aac      	ldr	r4, [r5, #40]	@ 0x28
20022710:	ea40 00c6 	orr.w	r0, r0, r6, lsl #3
20022714:	f99d 6010 	ldrsb.w	r6, [sp, #16]
20022718:	f36f 0415 	bfc	r4, #0, #22
2002271c:	ea40 20c6 	orr.w	r0, r0, r6, lsl #11
20022720:	f99d 6014 	ldrsb.w	r6, [sp, #20]
20022724:	ea40 2006 	orr.w	r0, r0, r6, lsl #8
20022728:	f99d 6018 	ldrsb.w	r6, [sp, #24]
2002272c:	ea40 1086 	orr.w	r0, r0, r6, lsl #6
20022730:	ea40 3343 	orr.w	r3, r0, r3, lsl #13
20022734:	ea43 4282 	orr.w	r2, r3, r2, lsl #18
20022738:	ea42 5141 	orr.w	r1, r2, r1, lsl #21
2002273c:	4321      	orrs	r1, r4
2002273e:	62a9      	str	r1, [r5, #40]	@ 0x28
20022740:	bd70      	pop	{r4, r5, r6, pc}

20022742 <HAL_FLASH_MANUAL_CMD2>:
20022742:	b570      	push	{r4, r5, r6, lr}
20022744:	b1e8      	cbz	r0, 20022782 <HAL_FLASH_MANUAL_CMD2+0x40>
20022746:	6805      	ldr	r5, [r0, #0]
20022748:	f99d 601c 	ldrsb.w	r6, [sp, #28]
2002274c:	f99d 0020 	ldrsb.w	r0, [sp, #32]
20022750:	6bec      	ldr	r4, [r5, #60]	@ 0x3c
20022752:	ea40 00c6 	orr.w	r0, r0, r6, lsl #3
20022756:	f99d 6010 	ldrsb.w	r6, [sp, #16]
2002275a:	f36f 0415 	bfc	r4, #0, #22
2002275e:	ea40 20c6 	orr.w	r0, r0, r6, lsl #11
20022762:	f99d 6014 	ldrsb.w	r6, [sp, #20]
20022766:	ea40 2006 	orr.w	r0, r0, r6, lsl #8
2002276a:	f99d 6018 	ldrsb.w	r6, [sp, #24]
2002276e:	ea40 1086 	orr.w	r0, r0, r6, lsl #6
20022772:	ea40 3343 	orr.w	r3, r0, r3, lsl #13
20022776:	ea43 4282 	orr.w	r2, r3, r2, lsl #18
2002277a:	ea42 5141 	orr.w	r1, r2, r1, lsl #21
2002277e:	4321      	orrs	r1, r4
20022780:	63e9      	str	r1, [r5, #60]	@ 0x3c
20022782:	bd70      	pop	{r4, r5, r6, pc}

20022784 <HAL_FLASH_SET_ALIAS_RANGE>:
20022784:	b510      	push	{r4, lr}
20022786:	b158      	cbz	r0, 200227a0 <HAL_FLASH_SET_ALIAS_RANGE+0x1c>
20022788:	4b06      	ldr	r3, [pc, #24]	@ (200227a4 <HAL_FLASH_SET_ALIAS_RANGE+0x20>)
2002278a:	6804      	ldr	r4, [r0, #0]
2002278c:	f202 32ff 	addw	r2, r2, #1023	@ 0x3ff
20022790:	440a      	add	r2, r1
20022792:	4019      	ands	r1, r3
20022794:	6761      	str	r1, [r4, #116]	@ 0x74
20022796:	401a      	ands	r2, r3
20022798:	6803      	ldr	r3, [r0, #0]
2002279a:	2000      	movs	r0, #0
2002279c:	679a      	str	r2, [r3, #120]	@ 0x78
2002279e:	bd10      	pop	{r4, pc}
200227a0:	2001      	movs	r0, #1
200227a2:	e7fc      	b.n	2002279e <HAL_FLASH_SET_ALIAS_RANGE+0x1a>
200227a4:	fffffc00 	.word	0xfffffc00

200227a8 <HAL_FLASH_SET_ALIAS_OFFSET>:
200227a8:	b128      	cbz	r0, 200227b6 <HAL_FLASH_SET_ALIAS_OFFSET+0xe>
200227aa:	6803      	ldr	r3, [r0, #0]
200227ac:	f36f 0109 	bfc	r1, #0, #10
200227b0:	2000      	movs	r0, #0
200227b2:	67d9      	str	r1, [r3, #124]	@ 0x7c
200227b4:	4770      	bx	lr
200227b6:	2001      	movs	r0, #1
200227b8:	4770      	bx	lr

200227ba <HAL_FLASH_ENABLE_QSPI>:
200227ba:	b150      	cbz	r0, 200227d2 <HAL_FLASH_ENABLE_QSPI+0x18>
200227bc:	6803      	ldr	r3, [r0, #0]
200227be:	681a      	ldr	r2, [r3, #0]
200227c0:	b121      	cbz	r1, 200227cc <HAL_FLASH_ENABLE_QSPI+0x12>
200227c2:	f042 0201 	orr.w	r2, r2, #1
200227c6:	2000      	movs	r0, #0
200227c8:	601a      	str	r2, [r3, #0]
200227ca:	4770      	bx	lr
200227cc:	f022 0201 	bic.w	r2, r2, #1
200227d0:	e7f9      	b.n	200227c6 <HAL_FLASH_ENABLE_QSPI+0xc>
200227d2:	2001      	movs	r0, #1
200227d4:	4770      	bx	lr

200227d6 <HAL_FLASH_ENABLE_OPI>:
200227d6:	b150      	cbz	r0, 200227ee <HAL_FLASH_ENABLE_OPI+0x18>
200227d8:	6803      	ldr	r3, [r0, #0]
200227da:	681a      	ldr	r2, [r3, #0]
200227dc:	b121      	cbz	r1, 200227e8 <HAL_FLASH_ENABLE_OPI+0x12>
200227de:	f442 1200 	orr.w	r2, r2, #2097152	@ 0x200000
200227e2:	2000      	movs	r0, #0
200227e4:	601a      	str	r2, [r3, #0]
200227e6:	4770      	bx	lr
200227e8:	f422 1200 	bic.w	r2, r2, #2097152	@ 0x200000
200227ec:	e7f9      	b.n	200227e2 <HAL_FLASH_ENABLE_OPI+0xc>
200227ee:	2001      	movs	r0, #1
200227f0:	4770      	bx	lr

200227f2 <HAL_FLASH_ENABLE_HYPER>:
200227f2:	b148      	cbz	r0, 20022808 <HAL_FLASH_ENABLE_HYPER+0x16>
200227f4:	6802      	ldr	r2, [r0, #0]
200227f6:	6893      	ldr	r3, [r2, #8]
200227f8:	f023 0330 	bic.w	r3, r3, #48	@ 0x30
200227fc:	b109      	cbz	r1, 20022802 <HAL_FLASH_ENABLE_HYPER+0x10>
200227fe:	f043 0320 	orr.w	r3, r3, #32
20022802:	2000      	movs	r0, #0
20022804:	6093      	str	r3, [r2, #8]
20022806:	4770      	bx	lr
20022808:	2001      	movs	r0, #1
2002280a:	4770      	bx	lr

2002280c <HAL_FLASH_ENABLE_CMD2>:
2002280c:	b150      	cbz	r0, 20022824 <HAL_FLASH_ENABLE_CMD2+0x18>
2002280e:	6803      	ldr	r3, [r0, #0]
20022810:	681a      	ldr	r2, [r3, #0]
20022812:	b121      	cbz	r1, 2002281e <HAL_FLASH_ENABLE_CMD2+0x12>
20022814:	f442 3280 	orr.w	r2, r2, #65536	@ 0x10000
20022818:	2000      	movs	r0, #0
2002281a:	601a      	str	r2, [r3, #0]
2002281c:	4770      	bx	lr
2002281e:	f422 3280 	bic.w	r2, r2, #65536	@ 0x10000
20022822:	e7f9      	b.n	20022818 <HAL_FLASH_ENABLE_CMD2+0xc>
20022824:	2001      	movs	r0, #1
20022826:	4770      	bx	lr

20022828 <HAL_FLASH_STAUS_MATCH_CMD2>:
20022828:	b150      	cbz	r0, 20022840 <HAL_FLASH_STAUS_MATCH_CMD2+0x18>
2002282a:	6803      	ldr	r3, [r0, #0]
2002282c:	681a      	ldr	r2, [r3, #0]
2002282e:	b121      	cbz	r1, 2002283a <HAL_FLASH_STAUS_MATCH_CMD2+0x12>
20022830:	f442 2280 	orr.w	r2, r2, #262144	@ 0x40000
20022834:	2000      	movs	r0, #0
20022836:	601a      	str	r2, [r3, #0]
20022838:	4770      	bx	lr
2002283a:	f422 2280 	bic.w	r2, r2, #262144	@ 0x40000
2002283e:	e7f9      	b.n	20022834 <HAL_FLASH_STAUS_MATCH_CMD2+0xc>
20022840:	2001      	movs	r0, #1
20022842:	4770      	bx	lr

20022844 <HAL_FLASH_SET_CS_TIME>:
20022844:	b530      	push	{r4, r5, lr}
20022846:	b180      	cbz	r0, 2002286a <HAL_FLASH_SET_CS_TIME+0x26>
20022848:	6805      	ldr	r5, [r0, #0]
2002284a:	f8bd 000c 	ldrh.w	r0, [sp, #12]
2002284e:	68ac      	ldr	r4, [r5, #8]
20022850:	0680      	lsls	r0, r0, #26
20022852:	ea40 5383 	orr.w	r3, r0, r3, lsl #22
20022856:	2000      	movs	r0, #0
20022858:	ea43 4181 	orr.w	r1, r3, r1, lsl #18
2002285c:	f36f 149e 	bfc	r4, #6, #25
20022860:	ea41 1282 	orr.w	r2, r1, r2, lsl #6
20022864:	4322      	orrs	r2, r4
20022866:	60aa      	str	r2, [r5, #8]
20022868:	bd30      	pop	{r4, r5, pc}
2002286a:	2001      	movs	r0, #1
2002286c:	e7fc      	b.n	20022868 <HAL_FLASH_SET_CS_TIME+0x24>

2002286e <HAL_FLASH_SET_ROW_BOUNDARY>:
2002286e:	b130      	cbz	r0, 2002287e <HAL_FLASH_SET_ROW_BOUNDARY+0x10>
20022870:	6802      	ldr	r2, [r0, #0]
20022872:	2000      	movs	r0, #0
20022874:	6893      	ldr	r3, [r2, #8]
20022876:	f361 0302 	bfi	r3, r1, #0, #3
2002287a:	6093      	str	r3, [r2, #8]
2002287c:	4770      	bx	lr
2002287e:	2001      	movs	r0, #1
20022880:	4770      	bx	lr

20022882 <HAL_FLASH_SET_LEGACY>:
20022882:	b148      	cbz	r0, 20022898 <HAL_FLASH_SET_LEGACY+0x16>
20022884:	6802      	ldr	r2, [r0, #0]
20022886:	6893      	ldr	r3, [r2, #8]
20022888:	f023 0330 	bic.w	r3, r3, #48	@ 0x30
2002288c:	b109      	cbz	r1, 20022892 <HAL_FLASH_SET_LEGACY+0x10>
2002288e:	f043 0310 	orr.w	r3, r3, #16
20022892:	2000      	movs	r0, #0
20022894:	6093      	str	r3, [r2, #8]
20022896:	4770      	bx	lr
20022898:	2001      	movs	r0, #1
2002289a:	4770      	bx	lr

2002289c <HAL_FLASH_SET_DUAL_MODE>:
2002289c:	b150      	cbz	r0, 200228b4 <HAL_FLASH_SET_DUAL_MODE+0x18>
2002289e:	6803      	ldr	r3, [r0, #0]
200228a0:	681a      	ldr	r2, [r3, #0]
200228a2:	b121      	cbz	r1, 200228ae <HAL_FLASH_SET_DUAL_MODE+0x12>
200228a4:	f042 7280 	orr.w	r2, r2, #16777216	@ 0x1000000
200228a8:	2000      	movs	r0, #0
200228aa:	601a      	str	r2, [r3, #0]
200228ac:	4770      	bx	lr
200228ae:	f022 7280 	bic.w	r2, r2, #16777216	@ 0x1000000
200228b2:	e7f9      	b.n	200228a8 <HAL_FLASH_SET_DUAL_MODE+0xc>
200228b4:	2001      	movs	r0, #1
200228b6:	4770      	bx	lr

200228b8 <HAL_FLASH_SET_X16_MODE>:
200228b8:	b150      	cbz	r0, 200228d0 <HAL_FLASH_SET_X16_MODE+0x18>
200228ba:	6803      	ldr	r3, [r0, #0]
200228bc:	681a      	ldr	r2, [r3, #0]
200228be:	b121      	cbz	r1, 200228ca <HAL_FLASH_SET_X16_MODE+0x12>
200228c0:	f442 0200 	orr.w	r2, r2, #8388608	@ 0x800000
200228c4:	2000      	movs	r0, #0
200228c6:	601a      	str	r2, [r3, #0]
200228c8:	4770      	bx	lr
200228ca:	f422 0200 	bic.w	r2, r2, #8388608	@ 0x800000
200228ce:	e7f9      	b.n	200228c4 <HAL_FLASH_SET_X16_MODE+0xc>
200228d0:	2001      	movs	r0, #1
200228d2:	4770      	bx	lr

200228d4 <HAL_MPI_EN_FIXLAT>:
200228d4:	2000      	movs	r0, #0
200228d6:	4770      	bx	lr

200228d8 <HAL_MPI_ENABLE_DQS>:
200228d8:	fab0 f080 	clz	r0, r0
200228dc:	0940      	lsrs	r0, r0, #5
200228de:	4770      	bx	lr

200228e0 <HAL_MPI_SET_DQS_DELAY>:
200228e0:	b138      	cbz	r0, 200228f2 <HAL_MPI_SET_DQS_DELAY+0x12>
200228e2:	6802      	ldr	r2, [r0, #0]
200228e4:	2000      	movs	r0, #0
200228e6:	6d93      	ldr	r3, [r2, #88]	@ 0x58
200228e8:	f023 03ff 	bic.w	r3, r3, #255	@ 0xff
200228ec:	4319      	orrs	r1, r3
200228ee:	6591      	str	r1, [r2, #88]	@ 0x58
200228f0:	4770      	bx	lr
200228f2:	2001      	movs	r0, #1
200228f4:	4770      	bx	lr

200228f6 <HAL_MPI_SET_SCK>:
200228f6:	b150      	cbz	r0, 2002290e <HAL_MPI_SET_SCK+0x18>
200228f8:	6800      	ldr	r0, [r0, #0]
200228fa:	0412      	lsls	r2, r2, #16
200228fc:	6d83      	ldr	r3, [r0, #88]	@ 0x58
200228fe:	ea42 2101 	orr.w	r1, r2, r1, lsl #8
20022902:	f36f 2310 	bfc	r3, #8, #9
20022906:	4319      	orrs	r1, r3
20022908:	6581      	str	r1, [r0, #88]	@ 0x58
2002290a:	2000      	movs	r0, #0
2002290c:	4770      	bx	lr
2002290e:	2001      	movs	r0, #1
20022910:	4770      	bx	lr

20022912 <HAL_MPI_CFG_DTR>:
20022912:	6803      	ldr	r3, [r0, #0]
20022914:	6d9a      	ldr	r2, [r3, #88]	@ 0x58
20022916:	b121      	cbz	r1, 20022922 <HAL_MPI_CFG_DTR+0x10>
20022918:	f422 3280 	bic.w	r2, r2, #65536	@ 0x10000
2002291c:	2000      	movs	r0, #0
2002291e:	659a      	str	r2, [r3, #88]	@ 0x58
20022920:	4770      	bx	lr
20022922:	f442 3280 	orr.w	r2, r2, #65536	@ 0x10000
20022926:	e7f9      	b.n	2002291c <HAL_MPI_CFG_DTR+0xa>

20022928 <HAL_MPI_MODIFY_RCMD_DELAY>:
20022928:	b130      	cbz	r0, 20022938 <HAL_MPI_MODIFY_RCMD_DELAY+0x10>
2002292a:	6802      	ldr	r2, [r0, #0]
2002292c:	6c93      	ldr	r3, [r2, #72]	@ 0x48
2002292e:	f423 3378 	bic.w	r3, r3, #253952	@ 0x3e000
20022932:	ea43 3141 	orr.w	r1, r3, r1, lsl #13
20022936:	6491      	str	r1, [r2, #72]	@ 0x48
20022938:	4770      	bx	lr

2002293a <HAL_MPI_MODIFY_WCMD_DELAY>:
2002293a:	b130      	cbz	r0, 2002294a <HAL_MPI_MODIFY_WCMD_DELAY+0x10>
2002293c:	6802      	ldr	r2, [r0, #0]
2002293e:	6d13      	ldr	r3, [r2, #80]	@ 0x50
20022940:	f423 3378 	bic.w	r3, r3, #253952	@ 0x3e000
20022944:	ea43 3141 	orr.w	r1, r3, r1, lsl #13
20022948:	6511      	str	r1, [r2, #80]	@ 0x50
2002294a:	4770      	bx	lr

2002294c <HAL_FLASH_SET_WDT>:
2002294c:	b148      	cbz	r0, 20022962 <HAL_FLASH_SET_WDT+0x16>
2002294e:	6803      	ldr	r3, [r0, #0]
20022950:	f8d3 2090 	ldr.w	r2, [r3, #144]	@ 0x90
20022954:	b109      	cbz	r1, 2002295a <HAL_FLASH_SET_WDT+0xe>
20022956:	f441 3180 	orr.w	r1, r1, #65536	@ 0x10000
2002295a:	2000      	movs	r0, #0
2002295c:	f8c3 1090 	str.w	r1, [r3, #144]	@ 0x90
20022960:	4770      	bx	lr
20022962:	2001      	movs	r0, #1
20022964:	4770      	bx	lr

20022966 <HAL_FLASH_CONFIG_AHB_READ>:
20022966:	b57f      	push	{r0, r1, r2, r3, r4, r5, r6, lr}
20022968:	4605      	mov	r5, r0
2002296a:	2800      	cmp	r0, #0
2002296c:	d03d      	beq.n	200229ea <HAL_FLASH_CONFIG_AHB_READ+0x84>
2002296e:	68c4      	ldr	r4, [r0, #12]
20022970:	b301      	cbz	r1, 200229b4 <HAL_FLASH_CONFIG_AHB_READ+0x4e>
20022972:	f894 306a 	ldrb.w	r3, [r4, #106]	@ 0x6a
20022976:	2b00      	cmp	r3, #0
20022978:	d037      	beq.n	200229ea <HAL_FLASH_CONFIG_AHB_READ+0x84>
2002297a:	f994 6072 	ldrsb.w	r6, [r4, #114]	@ 0x72
2002297e:	f994 306e 	ldrsb.w	r3, [r4, #110]	@ 0x6e
20022982:	f994 106c 	ldrsb.w	r1, [r4, #108]	@ 0x6c
20022986:	f994 206d 	ldrsb.w	r2, [r4, #109]	@ 0x6d
2002298a:	9603      	str	r6, [sp, #12]
2002298c:	f994 6071 	ldrsb.w	r6, [r4, #113]	@ 0x71
20022990:	9602      	str	r6, [sp, #8]
20022992:	f994 6070 	ldrsb.w	r6, [r4, #112]	@ 0x70
20022996:	9601      	str	r6, [sp, #4]
20022998:	f994 406f 	ldrsb.w	r4, [r4, #111]	@ 0x6f
2002299c:	9400      	str	r4, [sp, #0]
2002299e:	f7ff fdf8 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
200229a2:	68eb      	ldr	r3, [r5, #12]
200229a4:	f893 106a 	ldrb.w	r1, [r3, #106]	@ 0x6a
200229a8:	4628      	mov	r0, r5
200229aa:	f7ff fde7 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
200229ae:	2000      	movs	r0, #0
200229b0:	b004      	add	sp, #16
200229b2:	bd70      	pop	{r4, r5, r6, pc}
200229b4:	f894 3046 	ldrb.w	r3, [r4, #70]	@ 0x46
200229b8:	b1bb      	cbz	r3, 200229ea <HAL_FLASH_CONFIG_AHB_READ+0x84>
200229ba:	f994 604e 	ldrsb.w	r6, [r4, #78]	@ 0x4e
200229be:	f994 304a 	ldrsb.w	r3, [r4, #74]	@ 0x4a
200229c2:	f994 1048 	ldrsb.w	r1, [r4, #72]	@ 0x48
200229c6:	f994 2049 	ldrsb.w	r2, [r4, #73]	@ 0x49
200229ca:	9603      	str	r6, [sp, #12]
200229cc:	f994 604d 	ldrsb.w	r6, [r4, #77]	@ 0x4d
200229d0:	9602      	str	r6, [sp, #8]
200229d2:	f994 604c 	ldrsb.w	r6, [r4, #76]	@ 0x4c
200229d6:	9601      	str	r6, [sp, #4]
200229d8:	f994 404b 	ldrsb.w	r4, [r4, #75]	@ 0x4b
200229dc:	9400      	str	r4, [sp, #0]
200229de:	f7ff fdd8 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
200229e2:	68eb      	ldr	r3, [r5, #12]
200229e4:	f893 1046 	ldrb.w	r1, [r3, #70]	@ 0x46
200229e8:	e7de      	b.n	200229a8 <HAL_FLASH_CONFIG_AHB_READ+0x42>
200229ea:	2001      	movs	r0, #1
200229ec:	e7e0      	b.n	200229b0 <HAL_FLASH_CONFIG_AHB_READ+0x4a>

200229ee <HAL_FLASH_CONFIG_FULL_AHB_READ>:
200229ee:	b57f      	push	{r0, r1, r2, r3, r4, r5, r6, lr}
200229f0:	4605      	mov	r5, r0
200229f2:	2800      	cmp	r0, #0
200229f4:	d036      	beq.n	20022a64 <HAL_FLASH_CONFIG_FULL_AHB_READ+0x76>
200229f6:	68c4      	ldr	r4, [r0, #12]
200229f8:	b1e1      	cbz	r1, 20022a34 <HAL_FLASH_CONFIG_FULL_AHB_READ+0x46>
200229fa:	f994 616e 	ldrsb.w	r6, [r4, #366]	@ 0x16e
200229fe:	f994 316a 	ldrsb.w	r3, [r4, #362]	@ 0x16a
20022a02:	f994 1168 	ldrsb.w	r1, [r4, #360]	@ 0x168
20022a06:	f994 2169 	ldrsb.w	r2, [r4, #361]	@ 0x169
20022a0a:	9603      	str	r6, [sp, #12]
20022a0c:	f994 616d 	ldrsb.w	r6, [r4, #365]	@ 0x16d
20022a10:	9602      	str	r6, [sp, #8]
20022a12:	f994 616c 	ldrsb.w	r6, [r4, #364]	@ 0x16c
20022a16:	9601      	str	r6, [sp, #4]
20022a18:	f994 416b 	ldrsb.w	r4, [r4, #363]	@ 0x16b
20022a1c:	9400      	str	r4, [sp, #0]
20022a1e:	f7ff fdb8 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
20022a22:	68eb      	ldr	r3, [r5, #12]
20022a24:	f893 1166 	ldrb.w	r1, [r3, #358]	@ 0x166
20022a28:	4628      	mov	r0, r5
20022a2a:	f7ff fda7 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
20022a2e:	2000      	movs	r0, #0
20022a30:	b004      	add	sp, #16
20022a32:	bd70      	pop	{r4, r5, r6, pc}
20022a34:	f994 615c 	ldrsb.w	r6, [r4, #348]	@ 0x15c
20022a38:	f994 3158 	ldrsb.w	r3, [r4, #344]	@ 0x158
20022a3c:	f994 1156 	ldrsb.w	r1, [r4, #342]	@ 0x156
20022a40:	f994 2157 	ldrsb.w	r2, [r4, #343]	@ 0x157
20022a44:	9603      	str	r6, [sp, #12]
20022a46:	f994 615b 	ldrsb.w	r6, [r4, #347]	@ 0x15b
20022a4a:	9602      	str	r6, [sp, #8]
20022a4c:	f994 615a 	ldrsb.w	r6, [r4, #346]	@ 0x15a
20022a50:	9601      	str	r6, [sp, #4]
20022a52:	f994 4159 	ldrsb.w	r4, [r4, #345]	@ 0x159
20022a56:	9400      	str	r4, [sp, #0]
20022a58:	f7ff fd9b 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
20022a5c:	68eb      	ldr	r3, [r5, #12]
20022a5e:	f893 1154 	ldrb.w	r1, [r3, #340]	@ 0x154
20022a62:	e7e1      	b.n	20022a28 <HAL_FLASH_CONFIG_FULL_AHB_READ+0x3a>
20022a64:	2001      	movs	r0, #1
20022a66:	e7e3      	b.n	20022a30 <HAL_FLASH_CONFIG_FULL_AHB_READ+0x42>

20022a68 <HAL_FLASH_PRE_CMD>:
20022a68:	b530      	push	{r4, r5, lr}
20022a6a:	68c4      	ldr	r4, [r0, #12]
20022a6c:	b087      	sub	sp, #28
20022a6e:	b304      	cbz	r4, 20022ab2 <HAL_FLASH_PRE_CMD+0x4a>
20022a70:	2938      	cmp	r1, #56	@ 0x38
20022a72:	d81e      	bhi.n	20022ab2 <HAL_FLASH_PRE_CMD+0x4a>
20022a74:	eb01 01c1 	add.w	r1, r1, r1, lsl #3
20022a78:	440c      	add	r4, r1
20022a7a:	7c23      	ldrb	r3, [r4, #16]
20022a7c:	b1cb      	cbz	r3, 20022ab2 <HAL_FLASH_PRE_CMD+0x4a>
20022a7e:	f994 5018 	ldrsb.w	r5, [r4, #24]
20022a82:	f994 3013 	ldrsb.w	r3, [r4, #19]
20022a86:	f994 2012 	ldrsb.w	r2, [r4, #18]
20022a8a:	f994 1011 	ldrsb.w	r1, [r4, #17]
20022a8e:	9504      	str	r5, [sp, #16]
20022a90:	f994 5017 	ldrsb.w	r5, [r4, #23]
20022a94:	9503      	str	r5, [sp, #12]
20022a96:	f994 5016 	ldrsb.w	r5, [r4, #22]
20022a9a:	9502      	str	r5, [sp, #8]
20022a9c:	f994 5015 	ldrsb.w	r5, [r4, #21]
20022aa0:	9501      	str	r5, [sp, #4]
20022aa2:	f994 4014 	ldrsb.w	r4, [r4, #20]
20022aa6:	9400      	str	r4, [sp, #0]
20022aa8:	f7ff fe2a 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20022aac:	2000      	movs	r0, #0
20022aae:	b007      	add	sp, #28
20022ab0:	bd30      	pop	{r4, r5, pc}
20022ab2:	2001      	movs	r0, #1
20022ab4:	e7fb      	b.n	20022aae <HAL_FLASH_PRE_CMD+0x46>

20022ab6 <HAL_FLASH_ISSUE_CMD>:
20022ab6:	b5f0      	push	{r4, r5, r6, r7, lr}
20022ab8:	68c4      	ldr	r4, [r0, #12]
20022aba:	4606      	mov	r6, r0
20022abc:	4617      	mov	r7, r2
20022abe:	b087      	sub	sp, #28
20022ac0:	b354      	cbz	r4, 20022b18 <HAL_FLASH_ISSUE_CMD+0x62>
20022ac2:	2938      	cmp	r1, #56	@ 0x38
20022ac4:	d828      	bhi.n	20022b18 <HAL_FLASH_ISSUE_CMD+0x62>
20022ac6:	eb01 05c1 	add.w	r5, r1, r1, lsl #3
20022aca:	442c      	add	r4, r5
20022acc:	7c23      	ldrb	r3, [r4, #16]
20022ace:	b31b      	cbz	r3, 20022b18 <HAL_FLASH_ISSUE_CMD+0x62>
20022ad0:	f994 c018 	ldrsb.w	ip, [r4, #24]
20022ad4:	f994 3013 	ldrsb.w	r3, [r4, #19]
20022ad8:	f994 2012 	ldrsb.w	r2, [r4, #18]
20022adc:	f994 1011 	ldrsb.w	r1, [r4, #17]
20022ae0:	f8cd c010 	str.w	ip, [sp, #16]
20022ae4:	f994 c017 	ldrsb.w	ip, [r4, #23]
20022ae8:	f8cd c00c 	str.w	ip, [sp, #12]
20022aec:	f994 c016 	ldrsb.w	ip, [r4, #22]
20022af0:	f8cd c008 	str.w	ip, [sp, #8]
20022af4:	f994 c015 	ldrsb.w	ip, [r4, #21]
20022af8:	f8cd c004 	str.w	ip, [sp, #4]
20022afc:	f994 4014 	ldrsb.w	r4, [r4, #20]
20022b00:	9400      	str	r4, [sp, #0]
20022b02:	f7ff fdfd 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20022b06:	68f3      	ldr	r3, [r6, #12]
20022b08:	463a      	mov	r2, r7
20022b0a:	442b      	add	r3, r5
20022b0c:	4630      	mov	r0, r6
20022b0e:	7c19      	ldrb	r1, [r3, #16]
20022b10:	f7ff fdb1 	bl	20022676 <HAL_FLASH_SET_CMD>
20022b14:	b007      	add	sp, #28
20022b16:	bdf0      	pop	{r4, r5, r6, r7, pc}
20022b18:	2001      	movs	r0, #1
20022b1a:	e7fb      	b.n	20022b14 <HAL_FLASH_ISSUE_CMD+0x5e>

20022b1c <HAL_FLASH_ISSUE_CMD_SEQ>:
20022b1c:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
20022b20:	4690      	mov	r8, r2
20022b22:	68c2      	ldr	r2, [r0, #12]
20022b24:	4604      	mov	r4, r0
20022b26:	b086      	sub	sp, #24
20022b28:	2a00      	cmp	r2, #0
20022b2a:	d073      	beq.n	20022c14 <HAL_FLASH_ISSUE_CMD_SEQ+0xf8>
20022b2c:	2938      	cmp	r1, #56	@ 0x38
20022b2e:	d871      	bhi.n	20022c14 <HAL_FLASH_ISSUE_CMD_SEQ+0xf8>
20022b30:	eb01 07c1 	add.w	r7, r1, r1, lsl #3
20022b34:	19d6      	adds	r6, r2, r7
20022b36:	7c31      	ldrb	r1, [r6, #16]
20022b38:	2900      	cmp	r1, #0
20022b3a:	d06b      	beq.n	20022c14 <HAL_FLASH_ISSUE_CMD_SEQ+0xf8>
20022b3c:	2b38      	cmp	r3, #56	@ 0x38
20022b3e:	d869      	bhi.n	20022c14 <HAL_FLASH_ISSUE_CMD_SEQ+0xf8>
20022b40:	eb03 05c3 	add.w	r5, r3, r3, lsl #3
20022b44:	442a      	add	r2, r5
20022b46:	7c13      	ldrb	r3, [r2, #16]
20022b48:	2b00      	cmp	r3, #0
20022b4a:	d063      	beq.n	20022c14 <HAL_FLASH_ISSUE_CMD_SEQ+0xf8>
20022b4c:	f996 c018 	ldrsb.w	ip, [r6, #24]
20022b50:	f996 3013 	ldrsb.w	r3, [r6, #19]
20022b54:	f996 2012 	ldrsb.w	r2, [r6, #18]
20022b58:	f996 1011 	ldrsb.w	r1, [r6, #17]
20022b5c:	f8cd c010 	str.w	ip, [sp, #16]
20022b60:	f996 c017 	ldrsb.w	ip, [r6, #23]
20022b64:	f8cd c00c 	str.w	ip, [sp, #12]
20022b68:	f996 c016 	ldrsb.w	ip, [r6, #22]
20022b6c:	f8cd c008 	str.w	ip, [sp, #8]
20022b70:	f996 c015 	ldrsb.w	ip, [r6, #21]
20022b74:	f8cd c004 	str.w	ip, [sp, #4]
20022b78:	f996 6014 	ldrsb.w	r6, [r6, #20]
20022b7c:	9600      	str	r6, [sp, #0]
20022b7e:	f7ff fdbf 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20022b82:	68e0      	ldr	r0, [r4, #12]
20022b84:	4428      	add	r0, r5
20022b86:	f990 6018 	ldrsb.w	r6, [r0, #24]
20022b8a:	f990 3013 	ldrsb.w	r3, [r0, #19]
20022b8e:	f990 2012 	ldrsb.w	r2, [r0, #18]
20022b92:	f990 1011 	ldrsb.w	r1, [r0, #17]
20022b96:	9604      	str	r6, [sp, #16]
20022b98:	f990 6017 	ldrsb.w	r6, [r0, #23]
20022b9c:	9603      	str	r6, [sp, #12]
20022b9e:	f990 6016 	ldrsb.w	r6, [r0, #22]
20022ba2:	9602      	str	r6, [sp, #8]
20022ba4:	f990 6015 	ldrsb.w	r6, [r0, #21]
20022ba8:	9601      	str	r6, [sp, #4]
20022baa:	f990 0014 	ldrsb.w	r0, [r0, #20]
20022bae:	9000      	str	r0, [sp, #0]
20022bb0:	4620      	mov	r0, r4
20022bb2:	f7ff fdc6 	bl	20022742 <HAL_FLASH_MANUAL_CMD2>
20022bb6:	2200      	movs	r2, #0
20022bb8:	6823      	ldr	r3, [r4, #0]
20022bba:	2101      	movs	r1, #1
20022bbc:	f8c3 2084 	str.w	r2, [r3, #132]	@ 0x84
20022bc0:	68e3      	ldr	r3, [r4, #12]
20022bc2:	6822      	ldr	r2, [r4, #0]
20022bc4:	442b      	add	r3, r5
20022bc6:	7c1b      	ldrb	r3, [r3, #16]
20022bc8:	4620      	mov	r0, r4
20022bca:	62d3      	str	r3, [r2, #44]	@ 0x2c
20022bcc:	6823      	ldr	r3, [r4, #0]
20022bce:	9a0c      	ldr	r2, [sp, #48]	@ 0x30
20022bd0:	f8c3 2088 	str.w	r2, [r3, #136]	@ 0x88
20022bd4:	f7ff fe1a 	bl	2002280c <HAL_FLASH_ENABLE_CMD2>
20022bd8:	4620      	mov	r0, r4
20022bda:	f7ff fe25 	bl	20022828 <HAL_FLASH_STAUS_MATCH_CMD2>
20022bde:	6823      	ldr	r3, [r4, #0]
20022be0:	f8c3 801c 	str.w	r8, [r3, #28]
20022be4:	68e3      	ldr	r3, [r4, #12]
20022be6:	6822      	ldr	r2, [r4, #0]
20022be8:	443b      	add	r3, r7
20022bea:	7c1b      	ldrb	r3, [r3, #16]
20022bec:	6193      	str	r3, [r2, #24]
20022bee:	4620      	mov	r0, r4
20022bf0:	f7ff fd63 	bl	200226ba <HAL_FLASH_STATUS_MATCH>
20022bf4:	2800      	cmp	r0, #0
20022bf6:	d0fa      	beq.n	20022bee <HAL_FLASH_ISSUE_CMD_SEQ+0xd2>
20022bf8:	2109      	movs	r1, #9
20022bfa:	4620      	mov	r0, r4
20022bfc:	f7ff fd57 	bl	200226ae <HAL_FLASH_CLR_STATUS>
20022c00:	2100      	movs	r1, #0
20022c02:	f7ff fe03 	bl	2002280c <HAL_FLASH_ENABLE_CMD2>
20022c06:	4620      	mov	r0, r4
20022c08:	f7ff fe0e 	bl	20022828 <HAL_FLASH_STAUS_MATCH_CMD2>
20022c0c:	4608      	mov	r0, r1
20022c0e:	b006      	add	sp, #24
20022c10:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
20022c14:	2001      	movs	r0, #1
20022c16:	e7fa      	b.n	20022c0e <HAL_FLASH_ISSUE_CMD_SEQ+0xf2>

20022c18 <nor_qspi_switch>:
20022c18:	b570      	push	{r4, r5, r6, lr}
20022c1a:	4604      	mov	r4, r0
20022c1c:	b3e0      	cbz	r0, 20022c98 <nor_qspi_switch+0x80>
20022c1e:	68c3      	ldr	r3, [r0, #12]
20022c20:	b3d3      	cbz	r3, 20022c98 <nor_qspi_switch+0x80>
20022c22:	b3c9      	cbz	r1, 20022c98 <nor_qspi_switch+0x80>
20022c24:	f893 5193 	ldrb.w	r5, [r3, #403]	@ 0x193
20022c28:	2101      	movs	r1, #1
20022c2a:	b3b5      	cbz	r5, 20022c9a <nor_qspi_switch+0x82>
20022c2c:	f7ff fcfe 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022c30:	2200      	movs	r2, #0
20022c32:	2114      	movs	r1, #20
20022c34:	4620      	mov	r0, r4
20022c36:	f7ff ff3e 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022c3a:	4620      	mov	r0, r4
20022c3c:	f7ff fd4c 	bl	200226d8 <HAL_FLASH_READ32>
20022c40:	f010 0501 	ands.w	r5, r0, #1
20022c44:	d000      	beq.n	20022c48 <nor_qspi_switch+0x30>
20022c46:	e7fe      	b.n	20022c46 <nor_qspi_switch+0x2e>
20022c48:	462a      	mov	r2, r5
20022c4a:	2115      	movs	r1, #21
20022c4c:	4620      	mov	r0, r4
20022c4e:	f7ff ff32 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022c52:	4606      	mov	r6, r0
20022c54:	b120      	cbz	r0, 20022c60 <nor_qspi_switch+0x48>
20022c56:	462a      	mov	r2, r5
20022c58:	4629      	mov	r1, r5
20022c5a:	4620      	mov	r0, r4
20022c5c:	f7ff ff2b 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022c60:	2102      	movs	r1, #2
20022c62:	4620      	mov	r0, r4
20022c64:	f7ff fcdb 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20022c68:	2101      	movs	r1, #1
20022c6a:	4620      	mov	r0, r4
20022c6c:	f7ff fcde 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022c70:	2200      	movs	r2, #0
20022c72:	212b      	movs	r1, #43	@ 0x2b
20022c74:	4620      	mov	r0, r4
20022c76:	f7ff ff1e 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022c7a:	b16e      	cbz	r6, 20022c98 <nor_qspi_switch+0x80>
20022c7c:	2101      	movs	r1, #1
20022c7e:	4620      	mov	r0, r4
20022c80:	f7ff fcd4 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022c84:	2200      	movs	r2, #0
20022c86:	2102      	movs	r1, #2
20022c88:	4620      	mov	r0, r4
20022c8a:	f7ff ff14 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022c8e:	4620      	mov	r0, r4
20022c90:	f7ff fd19 	bl	200226c6 <HAL_FLASH_IS_PROG_DONE>
20022c94:	2800      	cmp	r0, #0
20022c96:	d0f5      	beq.n	20022c84 <nor_qspi_switch+0x6c>
20022c98:	bd70      	pop	{r4, r5, r6, pc}
20022c9a:	f7ff fcc7 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022c9e:	462a      	mov	r2, r5
20022ca0:	2102      	movs	r1, #2
20022ca2:	4620      	mov	r0, r4
20022ca4:	f7ff ff07 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022ca8:	4620      	mov	r0, r4
20022caa:	f7ff fd15 	bl	200226d8 <HAL_FLASH_READ32>
20022cae:	462a      	mov	r2, r5
20022cb0:	2114      	movs	r1, #20
20022cb2:	4620      	mov	r0, r4
20022cb4:	f7ff feff 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022cb8:	b910      	cbnz	r0, 20022cc0 <nor_qspi_switch+0xa8>
20022cba:	4620      	mov	r0, r4
20022cbc:	f7ff fd0c 	bl	200226d8 <HAL_FLASH_READ32>
20022cc0:	68e3      	ldr	r3, [r4, #12]
20022cc2:	7a1b      	ldrb	r3, [r3, #8]
20022cc4:	b3ab      	cbz	r3, 20022d32 <nor_qspi_switch+0x11a>
20022cc6:	2101      	movs	r1, #1
20022cc8:	f003 050f 	and.w	r5, r3, #15
20022ccc:	091b      	lsrs	r3, r3, #4
20022cce:	fa01 f303 	lsl.w	r3, r1, r3
20022cd2:	b2db      	uxtb	r3, r3
20022cd4:	b10d      	cbz	r5, 20022cda <nor_qspi_switch+0xc2>
20022cd6:	461d      	mov	r5, r3
20022cd8:	2300      	movs	r3, #0
20022cda:	2200      	movs	r2, #0
20022cdc:	2115      	movs	r1, #21
20022cde:	4620      	mov	r0, r4
20022ce0:	ea43 2505 	orr.w	r5, r3, r5, lsl #8
20022ce4:	f7ff fee7 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022ce8:	4606      	mov	r6, r0
20022cea:	b120      	cbz	r0, 20022cf6 <nor_qspi_switch+0xde>
20022cec:	2200      	movs	r2, #0
20022cee:	4620      	mov	r0, r4
20022cf0:	4611      	mov	r1, r2
20022cf2:	f7ff fee0 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022cf6:	4629      	mov	r1, r5
20022cf8:	4620      	mov	r0, r4
20022cfa:	f7ff fc90 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20022cfe:	2102      	movs	r1, #2
20022d00:	4620      	mov	r0, r4
20022d02:	f7ff fc93 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022d06:	2200      	movs	r2, #0
20022d08:	2103      	movs	r1, #3
20022d0a:	4620      	mov	r0, r4
20022d0c:	f7ff fed3 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022d10:	2e00      	cmp	r6, #0
20022d12:	d0c1      	beq.n	20022c98 <nor_qspi_switch+0x80>
20022d14:	2101      	movs	r1, #1
20022d16:	4620      	mov	r0, r4
20022d18:	f7ff fc88 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022d1c:	2200      	movs	r2, #0
20022d1e:	2102      	movs	r1, #2
20022d20:	4620      	mov	r0, r4
20022d22:	f7ff fec8 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022d26:	4620      	mov	r0, r4
20022d28:	f7ff fccd 	bl	200226c6 <HAL_FLASH_IS_PROG_DONE>
20022d2c:	2800      	cmp	r0, #0
20022d2e:	d0f5      	beq.n	20022d1c <nor_qspi_switch+0x104>
20022d30:	e7b2      	b.n	20022c98 <nor_qspi_switch+0x80>
20022d32:	2502      	movs	r5, #2
20022d34:	e7d1      	b.n	20022cda <nor_qspi_switch+0xc2>

20022d36 <HAL_FLASH_SET_QUAL_SPI>:
20022d36:	b538      	push	{r3, r4, r5, lr}
20022d38:	4604      	mov	r4, r0
20022d3a:	460d      	mov	r5, r1
20022d3c:	f7ff ff6c 	bl	20022c18 <nor_qspi_switch>
20022d40:	4629      	mov	r1, r5
20022d42:	4620      	mov	r0, r4
20022d44:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
20022d48:	f7ff be0d 	b.w	20022966 <HAL_FLASH_CONFIG_AHB_READ>

20022d4c <HAL_FLASH_FADDR_SET_QSPI>:
20022d4c:	b538      	push	{r3, r4, r5, lr}
20022d4e:	4604      	mov	r4, r0
20022d50:	460d      	mov	r5, r1
20022d52:	f7ff ff61 	bl	20022c18 <nor_qspi_switch>
20022d56:	4629      	mov	r1, r5
20022d58:	4620      	mov	r0, r4
20022d5a:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
20022d5e:	f7ff be46 	b.w	200229ee <HAL_FLASH_CONFIG_FULL_AHB_READ>

20022d62 <HAL_FLASH_GET_NOR_ID>:
20022d62:	b510      	push	{r4, lr}
20022d64:	4604      	mov	r4, r0
20022d66:	b140      	cbz	r0, 20022d7a <HAL_FLASH_GET_NOR_ID+0x18>
20022d68:	6802      	ldr	r2, [r0, #0]
20022d6a:	6a93      	ldr	r3, [r2, #40]	@ 0x28
20022d6c:	f36f 0315 	bfc	r3, #0, #22
20022d70:	f443 2380 	orr.w	r3, r3, #262144	@ 0x40000
20022d74:	f043 0301 	orr.w	r3, r3, #1
20022d78:	6293      	str	r3, [r2, #40]	@ 0x28
20022d7a:	2103      	movs	r1, #3
20022d7c:	4620      	mov	r0, r4
20022d7e:	f7ff fc55 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022d82:	2200      	movs	r2, #0
20022d84:	219f      	movs	r1, #159	@ 0x9f
20022d86:	4620      	mov	r0, r4
20022d88:	f7ff fc75 	bl	20022676 <HAL_FLASH_SET_CMD>
20022d8c:	4620      	mov	r0, r4
20022d8e:	f7ff fca3 	bl	200226d8 <HAL_FLASH_READ32>
20022d92:	f020 407f 	bic.w	r0, r0, #4278190080	@ 0xff000000
20022d96:	bd10      	pop	{r4, pc}

20022d98 <HAL_FLASH_CLR_PROTECT>:
20022d98:	b570      	push	{r4, r5, r6, lr}
20022d9a:	4604      	mov	r4, r0
20022d9c:	2800      	cmp	r0, #0
20022d9e:	d03e      	beq.n	20022e1e <HAL_FLASH_CLR_PROTECT+0x86>
20022da0:	68c3      	ldr	r3, [r0, #12]
20022da2:	2101      	movs	r1, #1
20022da4:	f893 5193 	ldrb.w	r5, [r3, #403]	@ 0x193
20022da8:	2d00      	cmp	r5, #0
20022daa:	d03b      	beq.n	20022e24 <HAL_FLASH_CLR_PROTECT+0x8c>
20022dac:	f7ff fc3e 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022db0:	2200      	movs	r2, #0
20022db2:	2102      	movs	r1, #2
20022db4:	4620      	mov	r0, r4
20022db6:	f7ff fe7e 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022dba:	bb88      	cbnz	r0, 20022e20 <HAL_FLASH_CLR_PROTECT+0x88>
20022dbc:	4620      	mov	r0, r4
20022dbe:	f7ff fc8b 	bl	200226d8 <HAL_FLASH_READ32>
20022dc2:	b2c0      	uxtb	r0, r0
20022dc4:	68e3      	ldr	r3, [r4, #12]
20022dc6:	79dd      	ldrb	r5, [r3, #7]
20022dc8:	b10d      	cbz	r5, 20022dce <HAL_FLASH_CLR_PROTECT+0x36>
20022dca:	ea20 0505 	bic.w	r5, r0, r5
20022dce:	2200      	movs	r2, #0
20022dd0:	2115      	movs	r1, #21
20022dd2:	4620      	mov	r0, r4
20022dd4:	f7ff fe6f 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022dd8:	4606      	mov	r6, r0
20022dda:	b120      	cbz	r0, 20022de6 <HAL_FLASH_CLR_PROTECT+0x4e>
20022ddc:	2200      	movs	r2, #0
20022dde:	4620      	mov	r0, r4
20022de0:	4611      	mov	r1, r2
20022de2:	f7ff fe68 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022de6:	4629      	mov	r1, r5
20022de8:	4620      	mov	r0, r4
20022dea:	f7ff fc18 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20022dee:	2101      	movs	r1, #1
20022df0:	4620      	mov	r0, r4
20022df2:	f7ff fc1b 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022df6:	2200      	movs	r2, #0
20022df8:	2103      	movs	r1, #3
20022dfa:	4620      	mov	r0, r4
20022dfc:	f7ff fe5b 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022e00:	b16e      	cbz	r6, 20022e1e <HAL_FLASH_CLR_PROTECT+0x86>
20022e02:	2101      	movs	r1, #1
20022e04:	4620      	mov	r0, r4
20022e06:	f7ff fc11 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022e0a:	2200      	movs	r2, #0
20022e0c:	2102      	movs	r1, #2
20022e0e:	4620      	mov	r0, r4
20022e10:	f7ff fe51 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022e14:	4620      	mov	r0, r4
20022e16:	f7ff fc56 	bl	200226c6 <HAL_FLASH_IS_PROG_DONE>
20022e1a:	2800      	cmp	r0, #0
20022e1c:	d0f5      	beq.n	20022e0a <HAL_FLASH_CLR_PROTECT+0x72>
20022e1e:	bd70      	pop	{r4, r5, r6, pc}
20022e20:	2000      	movs	r0, #0
20022e22:	e7cf      	b.n	20022dc4 <HAL_FLASH_CLR_PROTECT+0x2c>
20022e24:	f7ff fc02 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022e28:	462a      	mov	r2, r5
20022e2a:	2102      	movs	r1, #2
20022e2c:	4620      	mov	r0, r4
20022e2e:	f7ff fe42 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022e32:	2800      	cmp	r0, #0
20022e34:	d13e      	bne.n	20022eb4 <HAL_FLASH_CLR_PROTECT+0x11c>
20022e36:	4620      	mov	r0, r4
20022e38:	f7ff fc4e 	bl	200226d8 <HAL_FLASH_READ32>
20022e3c:	b2c6      	uxtb	r6, r0
20022e3e:	2200      	movs	r2, #0
20022e40:	2114      	movs	r1, #20
20022e42:	4620      	mov	r0, r4
20022e44:	f7ff fe37 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022e48:	b918      	cbnz	r0, 20022e52 <HAL_FLASH_CLR_PROTECT+0xba>
20022e4a:	4620      	mov	r0, r4
20022e4c:	f7ff fc44 	bl	200226d8 <HAL_FLASH_READ32>
20022e50:	b2c5      	uxtb	r5, r0
20022e52:	68e3      	ldr	r3, [r4, #12]
20022e54:	79d9      	ldrb	r1, [r3, #7]
20022e56:	b109      	cbz	r1, 20022e5c <HAL_FLASH_CLR_PROTECT+0xc4>
20022e58:	ea26 0101 	bic.w	r1, r6, r1
20022e5c:	2200      	movs	r2, #0
20022e5e:	4620      	mov	r0, r4
20022e60:	ea41 2505 	orr.w	r5, r1, r5, lsl #8
20022e64:	2115      	movs	r1, #21
20022e66:	f7ff fe26 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022e6a:	4606      	mov	r6, r0
20022e6c:	b120      	cbz	r0, 20022e78 <HAL_FLASH_CLR_PROTECT+0xe0>
20022e6e:	2200      	movs	r2, #0
20022e70:	4620      	mov	r0, r4
20022e72:	4611      	mov	r1, r2
20022e74:	f7ff fe1f 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022e78:	4629      	mov	r1, r5
20022e7a:	4620      	mov	r0, r4
20022e7c:	f7ff fbcf 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20022e80:	2102      	movs	r1, #2
20022e82:	4620      	mov	r0, r4
20022e84:	f7ff fbd2 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022e88:	2200      	movs	r2, #0
20022e8a:	2103      	movs	r1, #3
20022e8c:	4620      	mov	r0, r4
20022e8e:	f7ff fe12 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022e92:	2e00      	cmp	r6, #0
20022e94:	d0c3      	beq.n	20022e1e <HAL_FLASH_CLR_PROTECT+0x86>
20022e96:	2101      	movs	r1, #1
20022e98:	4620      	mov	r0, r4
20022e9a:	f7ff fbc7 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022e9e:	2200      	movs	r2, #0
20022ea0:	2102      	movs	r1, #2
20022ea2:	4620      	mov	r0, r4
20022ea4:	f7ff fe07 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022ea8:	4620      	mov	r0, r4
20022eaa:	f7ff fc0c 	bl	200226c6 <HAL_FLASH_IS_PROG_DONE>
20022eae:	2800      	cmp	r0, #0
20022eb0:	d0f5      	beq.n	20022e9e <HAL_FLASH_CLR_PROTECT+0x106>
20022eb2:	e7b4      	b.n	20022e1e <HAL_FLASH_CLR_PROTECT+0x86>
20022eb4:	462e      	mov	r6, r5
20022eb6:	e7c2      	b.n	20022e3e <HAL_FLASH_CLR_PROTECT+0xa6>

20022eb8 <HAL_FLASH_PreInit>:
20022eb8:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20022eba:	4604      	mov	r4, r0
20022ebc:	b358      	cbz	r0, 20022f16 <HAL_FLASH_PreInit+0x5e>
20022ebe:	2300      	movs	r3, #0
20022ec0:	22ff      	movs	r2, #255	@ 0xff
20022ec2:	2101      	movs	r1, #1
20022ec4:	f04f 2650 	mov.w	r6, #1342197760	@ 0x50005000
20022ec8:	6805      	ldr	r5, [r0, #0]
20022eca:	6043      	str	r3, [r0, #4]
20022ecc:	f880 102a 	strb.w	r1, [r0, #42]	@ 0x2a
20022ed0:	f880 3028 	strb.w	r3, [r0, #40]	@ 0x28
20022ed4:	f8c5 208c 	str.w	r2, [r5, #140]	@ 0x8c
20022ed8:	6805      	ldr	r5, [r0, #0]
20022eda:	f8c5 6080 	str.w	r6, [r5, #128]	@ 0x80
20022ede:	6805      	ldr	r5, [r0, #0]
20022ee0:	622a      	str	r2, [r5, #32]
20022ee2:	6805      	ldr	r5, [r0, #0]
20022ee4:	646a      	str	r2, [r5, #68]	@ 0x44
20022ee6:	f880 302b 	strb.w	r3, [r0, #43]	@ 0x2b
20022eea:	6083      	str	r3, [r0, #8]
20022eec:	f7ff fc65 	bl	200227ba <HAL_FLASH_ENABLE_QSPI>
20022ef0:	4620      	mov	r0, r4
20022ef2:	f7ff ff36 	bl	20022d62 <HAL_FLASH_GET_NOR_ID>
20022ef6:	f3c0 2707 	ubfx	r7, r0, #8, #8
20022efa:	f3c0 4507 	ubfx	r5, r0, #16, #8
20022efe:	b2c6      	uxtb	r6, r0
20022f00:	4629      	mov	r1, r5
20022f02:	463a      	mov	r2, r7
20022f04:	4630      	mov	r0, r6
20022f06:	f002 f809 	bl	20024f1c <spi_flash_get_cmd_by_id>
20022f0a:	4601      	mov	r1, r0
20022f0c:	60e0      	str	r0, [r4, #12]
20022f0e:	b920      	cbnz	r0, 20022f1a <HAL_FLASH_PreInit+0x62>
20022f10:	4620      	mov	r0, r4
20022f12:	f7ff fc52 	bl	200227ba <HAL_FLASH_ENABLE_QSPI>
20022f16:	2001      	movs	r0, #1
20022f18:	e019      	b.n	20022f4e <HAL_FLASH_PreInit+0x96>
20022f1a:	463a      	mov	r2, r7
20022f1c:	4629      	mov	r1, r5
20022f1e:	4630      	mov	r0, r6
20022f20:	f002 f824 	bl	20024f6c <spi_flash_get_otp_base>
20022f24:	463a      	mov	r2, r7
20022f26:	63a0      	str	r0, [r4, #56]	@ 0x38
20022f28:	4629      	mov	r1, r5
20022f2a:	4630      	mov	r0, r6
20022f2c:	f001 ffce 	bl	20024ecc <spi_nor_get_ext_cfg_by_id>
20022f30:	63e0      	str	r0, [r4, #60]	@ 0x3c
20022f32:	b108      	cbz	r0, 20022f38 <HAL_FLASH_PreInit+0x80>
20022f34:	6803      	ldr	r3, [r0, #0]
20022f36:	63a3      	str	r3, [r4, #56]	@ 0x38
20022f38:	463a      	mov	r2, r7
20022f3a:	4629      	mov	r1, r5
20022f3c:	4630      	mov	r0, r6
20022f3e:	f002 f801 	bl	20024f44 <spi_flash_get_size_by_id>
20022f42:	b100      	cbz	r0, 20022f46 <HAL_FLASH_PreInit+0x8e>
20022f44:	6160      	str	r0, [r4, #20]
20022f46:	f894 502b 	ldrb.w	r5, [r4, #43]	@ 0x2b
20022f4a:	b10d      	cbz	r5, 20022f50 <HAL_FLASH_PreInit+0x98>
20022f4c:	2000      	movs	r0, #0
20022f4e:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20022f50:	4620      	mov	r0, r4
20022f52:	f7ff ff21 	bl	20022d98 <HAL_FLASH_CLR_PROTECT>
20022f56:	6963      	ldr	r3, [r4, #20]
20022f58:	f1b3 7f80 	cmp.w	r3, #16777216	@ 0x1000000
20022f5c:	d90d      	bls.n	20022f7a <HAL_FLASH_PreInit+0xc2>
20022f5e:	2121      	movs	r1, #33	@ 0x21
20022f60:	462a      	mov	r2, r5
20022f62:	4620      	mov	r0, r4
20022f64:	f7ff fda7 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022f68:	f894 1028 	ldrb.w	r1, [r4, #40]	@ 0x28
20022f6c:	b919      	cbnz	r1, 20022f76 <HAL_FLASH_PreInit+0xbe>
20022f6e:	4620      	mov	r0, r4
20022f70:	f7ff feec 	bl	20022d4c <HAL_FLASH_FADDR_SET_QSPI>
20022f74:	e7ea      	b.n	20022f4c <HAL_FLASH_PreInit+0x94>
20022f76:	2101      	movs	r1, #1
20022f78:	e7f9      	b.n	20022f6e <HAL_FLASH_PreInit+0xb6>
20022f7a:	f894 1028 	ldrb.w	r1, [r4, #40]	@ 0x28
20022f7e:	b919      	cbnz	r1, 20022f88 <HAL_FLASH_PreInit+0xd0>
20022f80:	4620      	mov	r0, r4
20022f82:	f7ff fed8 	bl	20022d36 <HAL_FLASH_SET_QUAL_SPI>
20022f86:	e7e1      	b.n	20022f4c <HAL_FLASH_PreInit+0x94>
20022f88:	2101      	movs	r1, #1
20022f8a:	e7f9      	b.n	20022f80 <HAL_FLASH_PreInit+0xc8>

20022f8c <HAL_QSPI_SET_CLK_INV>:
20022f8c:	b120      	cbz	r0, 20022f98 <HAL_QSPI_SET_CLK_INV+0xc>
20022f8e:	6802      	ldr	r2, [r0, #0]
20022f90:	6d93      	ldr	r3, [r2, #88]	@ 0x58
20022f92:	f443 3380 	orr.w	r3, r3, #65536	@ 0x10000
20022f96:	6593      	str	r3, [r2, #88]	@ 0x58
20022f98:	4770      	bx	lr

20022f9a <HAL_QSPI_READ_OTP>:
20022f9a:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
20022f9e:	4691      	mov	r9, r2
20022fa0:	4605      	mov	r5, r0
20022fa2:	2800      	cmp	r0, #0
20022fa4:	d044      	beq.n	20023030 <HAL_QSPI_READ_OTP+0x96>
20022fa6:	68c4      	ldr	r4, [r0, #12]
20022fa8:	b1b4      	cbz	r4, 20022fd8 <HAL_QSPI_READ_OTP+0x3e>
20022faa:	f5b1 5f80 	cmp.w	r1, #4096	@ 0x1000
20022fae:	d33f      	bcc.n	20023030 <HAL_QSPI_READ_OTP+0x96>
20022fb0:	79a2      	ldrb	r2, [r4, #6]
20022fb2:	3201      	adds	r2, #1
20022fb4:	ebb1 3f02 	cmp.w	r1, r2, lsl #12
20022fb8:	d23a      	bcs.n	20023030 <HAL_QSPI_READ_OTP+0x96>
20022fba:	7ae0      	ldrb	r0, [r4, #11]
20022fbc:	f3c1 0209 	ubfx	r2, r1, #0, #10
20022fc0:	441a      	add	r2, r3
20022fc2:	ebb2 2f00 	cmp.w	r2, r0, lsl #8
20022fc6:	d833      	bhi.n	20023030 <HAL_QSPI_READ_OTP+0x96>
20022fc8:	461c      	mov	r4, r3
20022fca:	2700      	movs	r7, #0
20022fcc:	46a2      	mov	sl, r4
20022fce:	6bab      	ldr	r3, [r5, #56]	@ 0x38
20022fd0:	18ce      	adds	r6, r1, r3
20022fd2:	f1ba 0f00 	cmp.w	sl, #0
20022fd6:	dc02      	bgt.n	20022fde <HAL_QSPI_READ_OTP+0x44>
20022fd8:	4620      	mov	r0, r4
20022fda:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
20022fde:	f1ba 0f40 	cmp.w	sl, #64	@ 0x40
20022fe2:	46d0      	mov	r8, sl
20022fe4:	bfa8      	it	ge
20022fe6:	f04f 0840 	movge.w	r8, #64	@ 0x40
20022fea:	4628      	mov	r0, r5
20022fec:	4641      	mov	r1, r8
20022fee:	f7ff fb1d 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20022ff2:	4632      	mov	r2, r6
20022ff4:	2132      	movs	r1, #50	@ 0x32
20022ff6:	4628      	mov	r0, r5
20022ff8:	f7ff fd5d 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20022ffc:	463b      	mov	r3, r7
20022ffe:	2f00      	cmp	r7, #0
20023000:	bfb8      	it	lt
20023002:	1cfb      	addlt	r3, r7, #3
20023004:	ea4f 01a8 	mov.w	r1, r8, asr #2
20023008:	f023 0203 	bic.w	r2, r3, #3
2002300c:	eb01 01a3 	add.w	r1, r1, r3, asr #2
20023010:	444a      	add	r2, r9
20023012:	eb09 0181 	add.w	r1, r9, r1, lsl #2
20023016:	428a      	cmp	r2, r1
20023018:	d104      	bne.n	20023024 <HAL_QSPI_READ_OTP+0x8a>
2002301a:	4447      	add	r7, r8
2002301c:	4446      	add	r6, r8
2002301e:	ebaa 0a08 	sub.w	sl, sl, r8
20023022:	e7d6      	b.n	20022fd2 <HAL_QSPI_READ_OTP+0x38>
20023024:	4628      	mov	r0, r5
20023026:	f7ff fb57 	bl	200226d8 <HAL_FLASH_READ32>
2002302a:	f842 0b04 	str.w	r0, [r2], #4
2002302e:	e7f2      	b.n	20023016 <HAL_QSPI_READ_OTP+0x7c>
20023030:	2400      	movs	r4, #0
20023032:	e7d1      	b.n	20022fd8 <HAL_QSPI_READ_OTP+0x3e>

20023034 <HAL_FLASH_RELEASE_DPD>:
20023034:	b538      	push	{r3, r4, r5, lr}
20023036:	4604      	mov	r4, r0
20023038:	b1d0      	cbz	r0, 20023070 <HAL_FLASH_RELEASE_DPD+0x3c>
2002303a:	6803      	ldr	r3, [r0, #0]
2002303c:	21ab      	movs	r1, #171	@ 0xab
2002303e:	681d      	ldr	r5, [r3, #0]
20023040:	f015 0501 	ands.w	r5, r5, #1
20023044:	bf02      	ittt	eq
20023046:	681a      	ldreq	r2, [r3, #0]
20023048:	f042 0201 	orreq.w	r2, r2, #1
2002304c:	601a      	streq	r2, [r3, #0]
2002304e:	6802      	ldr	r2, [r0, #0]
20023050:	6a93      	ldr	r3, [r2, #40]	@ 0x28
20023052:	f36f 0315 	bfc	r3, #0, #22
20023056:	f043 0301 	orr.w	r3, r3, #1
2002305a:	6293      	str	r3, [r2, #40]	@ 0x28
2002305c:	2200      	movs	r2, #0
2002305e:	f7ff fb0a 	bl	20022676 <HAL_FLASH_SET_CMD>
20023062:	b925      	cbnz	r5, 2002306e <HAL_FLASH_RELEASE_DPD+0x3a>
20023064:	6822      	ldr	r2, [r4, #0]
20023066:	6813      	ldr	r3, [r2, #0]
20023068:	f023 0301 	bic.w	r3, r3, #1
2002306c:	6013      	str	r3, [r2, #0]
2002306e:	bd38      	pop	{r3, r4, r5, pc}
20023070:	2001      	movs	r0, #1
20023072:	e7fc      	b.n	2002306e <HAL_FLASH_RELEASE_DPD+0x3a>

20023074 <flash_handle_valid>:
20023074:	b118      	cbz	r0, 2002307e <flash_handle_valid+0xa>
20023076:	68c0      	ldr	r0, [r0, #12]
20023078:	3800      	subs	r0, #0
2002307a:	bf18      	it	ne
2002307c:	2001      	movne	r0, #1
2002307e:	4770      	bx	lr

20023080 <HAL_GET_FLASH_MID>:
20023080:	2000      	movs	r0, #0
20023082:	4770      	bx	lr

20023084 <HAL_FLASH_DMA_START>:
20023084:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
20023088:	4688      	mov	r8, r1
2002308a:	4699      	mov	r9, r3
2002308c:	4604      	mov	r4, r0
2002308e:	2800      	cmp	r0, #0
20023090:	d045      	beq.n	2002311e <HAL_FLASH_DMA_START+0x9a>
20023092:	6883      	ldr	r3, [r0, #8]
20023094:	2b00      	cmp	r3, #0
20023096:	d042      	beq.n	2002311e <HAL_FLASH_DMA_START+0x9a>
20023098:	f1b9 0f00 	cmp.w	r9, #0
2002309c:	d03f      	beq.n	2002311e <HAL_FLASH_DMA_START+0x9a>
2002309e:	6801      	ldr	r1, [r0, #0]
200230a0:	680f      	ldr	r7, [r1, #0]
200230a2:	b332      	cbz	r2, 200230f2 <HAL_FLASH_DMA_START+0x6e>
200230a4:	2210      	movs	r2, #16
200230a6:	609a      	str	r2, [r3, #8]
200230a8:	2300      	movs	r3, #0
200230aa:	6882      	ldr	r2, [r0, #8]
200230ac:	464e      	mov	r6, r9
200230ae:	6153      	str	r3, [r2, #20]
200230b0:	6882      	ldr	r2, [r0, #8]
200230b2:	6193      	str	r3, [r2, #24]
200230b4:	6882      	ldr	r2, [r0, #8]
200230b6:	60d3      	str	r3, [r2, #12]
200230b8:	2280      	movs	r2, #128	@ 0x80
200230ba:	6883      	ldr	r3, [r0, #8]
200230bc:	611a      	str	r2, [r3, #16]
200230be:	6805      	ldr	r5, [r0, #0]
200230c0:	3504      	adds	r5, #4
200230c2:	68a0      	ldr	r0, [r4, #8]
200230c4:	f7fe fffa 	bl	200220bc <HAL_DMA_DeInit>
200230c8:	bb50      	cbnz	r0, 20023120 <HAL_FLASH_DMA_START+0x9c>
200230ca:	68a0      	ldr	r0, [r4, #8]
200230cc:	f7fe ff8a 	bl	20021fe4 <HAL_DMA_Init>
200230d0:	bb30      	cbnz	r0, 20023120 <HAL_FLASH_DMA_START+0x9c>
200230d2:	6823      	ldr	r3, [r4, #0]
200230d4:	f047 0720 	orr.w	r7, r7, #32
200230d8:	601f      	str	r7, [r3, #0]
200230da:	6822      	ldr	r2, [r4, #0]
200230dc:	f109 33ff 	add.w	r3, r9, #4294967295
200230e0:	6253      	str	r3, [r2, #36]	@ 0x24
200230e2:	4641      	mov	r1, r8
200230e4:	4633      	mov	r3, r6
200230e6:	462a      	mov	r2, r5
200230e8:	68a0      	ldr	r0, [r4, #8]
200230ea:	e8bd 47f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
200230ee:	f7ff b96d 	b.w	200223cc <HAL_DMA_Start>
200230f2:	f44f 7100 	mov.w	r1, #512	@ 0x200
200230f6:	609a      	str	r2, [r3, #8]
200230f8:	6883      	ldr	r3, [r0, #8]
200230fa:	f109 0603 	add.w	r6, r9, #3
200230fe:	6159      	str	r1, [r3, #20]
20023100:	f44f 6100 	mov.w	r1, #2048	@ 0x800
20023104:	6883      	ldr	r3, [r0, #8]
20023106:	4645      	mov	r5, r8
20023108:	6199      	str	r1, [r3, #24]
2002310a:	6883      	ldr	r3, [r0, #8]
2002310c:	08b6      	lsrs	r6, r6, #2
2002310e:	60da      	str	r2, [r3, #12]
20023110:	2280      	movs	r2, #128	@ 0x80
20023112:	6883      	ldr	r3, [r0, #8]
20023114:	611a      	str	r2, [r3, #16]
20023116:	6803      	ldr	r3, [r0, #0]
20023118:	f103 0804 	add.w	r8, r3, #4
2002311c:	e7d1      	b.n	200230c2 <HAL_FLASH_DMA_START+0x3e>
2002311e:	2001      	movs	r0, #1
20023120:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}

20023124 <HAL_FLASH_DMA_WAIT_DONE>:
20023124:	b510      	push	{r4, lr}
20023126:	460a      	mov	r2, r1
20023128:	4604      	mov	r4, r0
2002312a:	b170      	cbz	r0, 2002314a <HAL_FLASH_DMA_WAIT_DONE+0x26>
2002312c:	6880      	ldr	r0, [r0, #8]
2002312e:	b160      	cbz	r0, 2002314a <HAL_FLASH_DMA_WAIT_DONE+0x26>
20023130:	6b61      	ldr	r1, [r4, #52]	@ 0x34
20023132:	b111      	cbz	r1, 2002313a <HAL_FLASH_DMA_WAIT_DONE+0x16>
20023134:	f04f 32ff 	mov.w	r2, #4294967295
20023138:	2100      	movs	r1, #0
2002313a:	f7ff f82f 	bl	2002219c <HAL_DMA_PollForTransfer>
2002313e:	6822      	ldr	r2, [r4, #0]
20023140:	6813      	ldr	r3, [r2, #0]
20023142:	f023 0320 	bic.w	r3, r3, #32
20023146:	6013      	str	r3, [r2, #0]
20023148:	bd10      	pop	{r4, pc}
2002314a:	2001      	movs	r0, #1
2002314c:	e7fc      	b.n	20023148 <HAL_FLASH_DMA_WAIT_DONE+0x24>

2002314e <HAL_FLASH_ALIAS_CFG>:
2002314e:	b538      	push	{r3, r4, r5, lr}
20023150:	461d      	mov	r5, r3
20023152:	4604      	mov	r4, r0
20023154:	b158      	cbz	r0, 2002316e <HAL_FLASH_ALIAS_CFG+0x20>
20023156:	6903      	ldr	r3, [r0, #16]
20023158:	428b      	cmp	r3, r1
2002315a:	bf98      	it	ls
2002315c:	1ac9      	subls	r1, r1, r3
2002315e:	f7ff fb11 	bl	20022784 <HAL_FLASH_SET_ALIAS_RANGE>
20023162:	4629      	mov	r1, r5
20023164:	4620      	mov	r0, r4
20023166:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
2002316a:	f7ff bb1d 	b.w	200227a8 <HAL_FLASH_SET_ALIAS_OFFSET>
2002316e:	bd38      	pop	{r3, r4, r5, pc}

20023170 <nand_read_id>:
20023170:	b510      	push	{r4, lr}
20023172:	460b      	mov	r3, r1
20023174:	4604      	mov	r4, r0
20023176:	b086      	sub	sp, #24
20023178:	b320      	cbz	r0, 200231c4 <nand_read_id+0x54>
2002317a:	2908      	cmp	r1, #8
2002317c:	f04f 0100 	mov.w	r1, #0
20023180:	f04f 0201 	mov.w	r2, #1
20023184:	bf83      	ittte	hi
20023186:	460b      	movhi	r3, r1
20023188:	e9cd 1202 	strdhi	r1, r2, [sp, #8]
2002318c:	e9cd 1100 	strdhi	r1, r1, [sp]
20023190:	e9cd 1102 	strdls	r1, r1, [sp, #8]
20023194:	bf8e      	itee	hi
20023196:	4619      	movhi	r1, r3
20023198:	e9cd 1100 	strdls	r1, r1, [sp]
2002319c:	b25b      	sxtbls	r3, r3
2002319e:	9204      	str	r2, [sp, #16]
200231a0:	f7ff faae 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
200231a4:	2103      	movs	r1, #3
200231a6:	4620      	mov	r0, r4
200231a8:	f7ff fa40 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200231ac:	2200      	movs	r2, #0
200231ae:	219f      	movs	r1, #159	@ 0x9f
200231b0:	4620      	mov	r0, r4
200231b2:	f7ff fa60 	bl	20022676 <HAL_FLASH_SET_CMD>
200231b6:	4620      	mov	r0, r4
200231b8:	f7ff fa8e 	bl	200226d8 <HAL_FLASH_READ32>
200231bc:	f020 407f 	bic.w	r0, r0, #4278190080	@ 0xff000000
200231c0:	b006      	add	sp, #24
200231c2:	bd10      	pop	{r4, pc}
200231c4:	20ff      	movs	r0, #255	@ 0xff
200231c6:	e7fb      	b.n	200231c0 <nand_read_id+0x50>

200231c8 <HAL_NAND_CONF_ECC>:
200231c8:	b538      	push	{r3, r4, r5, lr}
200231ca:	460d      	mov	r5, r1
200231cc:	4604      	mov	r4, r0
200231ce:	b398      	cbz	r0, 20023238 <HAL_NAND_CONF_ECC+0x70>
200231d0:	68c3      	ldr	r3, [r0, #12]
200231d2:	b38b      	cbz	r3, 20023238 <HAL_NAND_CONF_ECC+0x70>
200231d4:	799a      	ldrb	r2, [r3, #6]
200231d6:	b392      	cbz	r2, 2002323e <HAL_NAND_CONF_ECC+0x76>
200231d8:	7a9b      	ldrb	r3, [r3, #10]
200231da:	b383      	cbz	r3, 2002323e <HAL_NAND_CONF_ECC+0x76>
200231dc:	2101      	movs	r1, #1
200231de:	f7ff fa25 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200231e2:	68e3      	ldr	r3, [r4, #12]
200231e4:	2102      	movs	r1, #2
200231e6:	799a      	ldrb	r2, [r3, #6]
200231e8:	4620      	mov	r0, r4
200231ea:	f7ff fc64 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200231ee:	4620      	mov	r0, r4
200231f0:	f7ff fa72 	bl	200226d8 <HAL_FLASH_READ32>
200231f4:	68e3      	ldr	r3, [r4, #12]
200231f6:	7a9b      	ldrb	r3, [r3, #10]
200231f8:	b1dd      	cbz	r5, 20023232 <HAL_NAND_CONF_ECC+0x6a>
200231fa:	ea43 0100 	orr.w	r1, r3, r0
200231fe:	4620      	mov	r0, r4
20023200:	f7ff fa0d 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20023204:	2101      	movs	r1, #1
20023206:	4620      	mov	r0, r4
20023208:	f7ff fa10 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
2002320c:	68e3      	ldr	r3, [r4, #12]
2002320e:	2103      	movs	r1, #3
20023210:	799a      	ldrb	r2, [r3, #6]
20023212:	4620      	mov	r0, r4
20023214:	f7ff fc4f 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023218:	68e3      	ldr	r3, [r4, #12]
2002321a:	f884 502d 	strb.w	r5, [r4, #45]	@ 0x2d
2002321e:	2102      	movs	r1, #2
20023220:	799a      	ldrb	r2, [r3, #6]
20023222:	4620      	mov	r0, r4
20023224:	f7ff fc47 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023228:	4620      	mov	r0, r4
2002322a:	f7ff fa55 	bl	200226d8 <HAL_FLASH_READ32>
2002322e:	2000      	movs	r0, #0
20023230:	bd38      	pop	{r3, r4, r5, pc}
20023232:	ea20 0103 	bic.w	r1, r0, r3
20023236:	e7e2      	b.n	200231fe <HAL_NAND_CONF_ECC+0x36>
20023238:	f04f 30ff 	mov.w	r0, #4294967295
2002323c:	e7f8      	b.n	20023230 <HAL_NAND_CONF_ECC+0x68>
2002323e:	f06f 0001 	mvn.w	r0, #1
20023242:	e7f5      	b.n	20023230 <HAL_NAND_CONF_ECC+0x68>

20023244 <HAL_NAND_GET_ECC_STATUS>:
20023244:	b510      	push	{r4, lr}
20023246:	4604      	mov	r4, r0
20023248:	b320      	cbz	r0, 20023294 <HAL_NAND_GET_ECC_STATUS+0x50>
2002324a:	68c2      	ldr	r2, [r0, #12]
2002324c:	b31a      	cbz	r2, 20023296 <HAL_NAND_GET_ECC_STATUS+0x52>
2002324e:	7913      	ldrb	r3, [r2, #4]
20023250:	b31b      	cbz	r3, 2002329a <HAL_NAND_GET_ECC_STATUS+0x56>
20023252:	79d3      	ldrb	r3, [r2, #7]
20023254:	b30b      	cbz	r3, 2002329a <HAL_NAND_GET_ECC_STATUS+0x56>
20023256:	2101      	movs	r1, #1
20023258:	f7ff f9e8 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
2002325c:	68e3      	ldr	r3, [r4, #12]
2002325e:	2102      	movs	r1, #2
20023260:	791a      	ldrb	r2, [r3, #4]
20023262:	4620      	mov	r0, r4
20023264:	f7ff fc27 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023268:	4620      	mov	r0, r4
2002326a:	f7ff fa35 	bl	200226d8 <HAL_FLASH_READ32>
2002326e:	f894 202c 	ldrb.w	r2, [r4, #44]	@ 0x2c
20023272:	2a3f      	cmp	r2, #63	@ 0x3f
20023274:	ea4f 1312 	mov.w	r3, r2, lsr #4
20023278:	d804      	bhi.n	20023284 <HAL_NAND_GET_ECC_STATUS+0x40>
2002327a:	2b01      	cmp	r3, #1
2002327c:	d808      	bhi.n	20023290 <HAL_NAND_GET_ECC_STATUS+0x4c>
2002327e:	f000 0030 	and.w	r0, r0, #48	@ 0x30
20023282:	e007      	b.n	20023294 <HAL_NAND_GET_ECC_STATUS+0x50>
20023284:	3b04      	subs	r3, #4
20023286:	2b01      	cmp	r3, #1
20023288:	d8f9      	bhi.n	2002327e <HAL_NAND_GET_ECC_STATUS+0x3a>
2002328a:	f000 00f0 	and.w	r0, r0, #240	@ 0xf0
2002328e:	e001      	b.n	20023294 <HAL_NAND_GET_ECC_STATUS+0x50>
20023290:	f000 0070 	and.w	r0, r0, #112	@ 0x70
20023294:	bd10      	pop	{r4, pc}
20023296:	4610      	mov	r0, r2
20023298:	e7fc      	b.n	20023294 <HAL_NAND_GET_ECC_STATUS+0x50>
2002329a:	4618      	mov	r0, r3
2002329c:	e7fa      	b.n	20023294 <HAL_NAND_GET_ECC_STATUS+0x50>
	...

200232a0 <HAL_NAND_CHECK_ECC>:
200232a0:	4603      	mov	r3, r0
200232a2:	1108      	asrs	r0, r1, #4
200232a4:	b172      	cbz	r2, 200232c4 <HAL_NAND_CHECK_ECC+0x24>
200232a6:	2b07      	cmp	r3, #7
200232a8:	d80c      	bhi.n	200232c4 <HAL_NAND_CHECK_ECC+0x24>
200232aa:	e8df f003 	tbb	[pc, r3]
200232ae:	0d04      	.short	0x0d04
200232b0:	3f352e18 	.word	0x3f352e18
200232b4:	4c47      	.short	0x4c47
200232b6:	b128      	cbz	r0, 200232c4 <HAL_NAND_CHECK_ECC+0x24>
200232b8:	2801      	cmp	r0, #1
200232ba:	6813      	ldr	r3, [r2, #0]
200232bc:	d10a      	bne.n	200232d4 <HAL_NAND_CHECK_ECC+0x34>
200232be:	f043 0301 	orr.w	r3, r3, #1
200232c2:	6013      	str	r3, [r2, #0]
200232c4:	2000      	movs	r0, #0
200232c6:	4770      	bx	lr
200232c8:	f020 0302 	bic.w	r3, r0, #2
200232cc:	2b01      	cmp	r3, #1
200232ce:	d003      	beq.n	200232d8 <HAL_NAND_CHECK_ECC+0x38>
200232d0:	b1d0      	cbz	r0, 20023308 <HAL_NAND_CHECK_ECC+0x68>
200232d2:	6813      	ldr	r3, [r2, #0]
200232d4:	4303      	orrs	r3, r0
200232d6:	e016      	b.n	20023306 <HAL_NAND_CHECK_ECC+0x66>
200232d8:	6813      	ldr	r3, [r2, #0]
200232da:	4303      	orrs	r3, r0
200232dc:	e7f1      	b.n	200232c2 <HAL_NAND_CHECK_ECC+0x22>
200232de:	2805      	cmp	r0, #5
200232e0:	d8f7      	bhi.n	200232d2 <HAL_NAND_CHECK_ECC+0x32>
200232e2:	a301      	add	r3, pc, #4	@ (adr r3, 200232e8 <HAL_NAND_CHECK_ECC+0x48>)
200232e4:	f853 f020 	ldr.w	pc, [r3, r0, lsl #2]
200232e8:	200232c5 	.word	0x200232c5
200232ec:	200232d9 	.word	0x200232d9
200232f0:	20023301 	.word	0x20023301
200232f4:	200232d9 	.word	0x200232d9
200232f8:	200232d3 	.word	0x200232d3
200232fc:	200232d9 	.word	0x200232d9
20023300:	6813      	ldr	r3, [r2, #0]
20023302:	f043 0302 	orr.w	r3, r3, #2
20023306:	6013      	str	r3, [r2, #0]
20023308:	4770      	bx	lr
2002330a:	2800      	cmp	r0, #0
2002330c:	d0da      	beq.n	200232c4 <HAL_NAND_CHECK_ECC+0x24>
2002330e:	1e43      	subs	r3, r0, #1
20023310:	2b05      	cmp	r3, #5
20023312:	6813      	ldr	r3, [r2, #0]
20023314:	d9e1      	bls.n	200232da <HAL_NAND_CHECK_ECC+0x3a>
20023316:	e7dd      	b.n	200232d4 <HAL_NAND_CHECK_ECC+0x34>
20023318:	07c3      	lsls	r3, r0, #31
2002331a:	f000 0103 	and.w	r1, r0, #3
2002331e:	d402      	bmi.n	20023326 <HAL_NAND_CHECK_ECC+0x86>
20023320:	2900      	cmp	r1, #0
20023322:	d0cf      	beq.n	200232c4 <HAL_NAND_CHECK_ECC+0x24>
20023324:	e7d5      	b.n	200232d2 <HAL_NAND_CHECK_ECC+0x32>
20023326:	6813      	ldr	r3, [r2, #0]
20023328:	430b      	orrs	r3, r1
2002332a:	e7ca      	b.n	200232c2 <HAL_NAND_CHECK_ECC+0x22>
2002332c:	2800      	cmp	r0, #0
2002332e:	d0c9      	beq.n	200232c4 <HAL_NAND_CHECK_ECC+0x24>
20023330:	6813      	ldr	r3, [r2, #0]
20023332:	2808      	cmp	r0, #8
20023334:	ea43 0300 	orr.w	r3, r3, r0
20023338:	dce5      	bgt.n	20023306 <HAL_NAND_CHECK_ECC+0x66>
2002333a:	e7c2      	b.n	200232c2 <HAL_NAND_CHECK_ECC+0x22>
2002333c:	2800      	cmp	r0, #0
2002333e:	d0c1      	beq.n	200232c4 <HAL_NAND_CHECK_ECC+0x24>
20023340:	1e43      	subs	r3, r0, #1
20023342:	2b01      	cmp	r3, #1
20023344:	e7e5      	b.n	20023312 <HAL_NAND_CHECK_ECC+0x72>
20023346:	2800      	cmp	r0, #0
20023348:	d0bc      	beq.n	200232c4 <HAL_NAND_CHECK_ECC+0x24>
2002334a:	1e43      	subs	r3, r0, #1
2002334c:	2b02      	cmp	r3, #2
2002334e:	e7e0      	b.n	20023312 <HAL_NAND_CHECK_ECC+0x72>

20023350 <HAL_NAND_GET_ECC_RESULT>:
20023350:	b510      	push	{r4, lr}
20023352:	f890 302d 	ldrb.w	r3, [r0, #45]	@ 0x2d
20023356:	4604      	mov	r4, r0
20023358:	b90b      	cbnz	r3, 2002335e <HAL_NAND_GET_ECC_RESULT+0xe>
2002335a:	2000      	movs	r0, #0
2002335c:	bd10      	pop	{r4, pc}
2002335e:	f7ff ff71 	bl	20023244 <HAL_NAND_GET_ECC_STATUS>
20023362:	4601      	mov	r1, r0
20023364:	2800      	cmp	r0, #0
20023366:	d0f8      	beq.n	2002335a <HAL_NAND_GET_ECC_RESULT+0xa>
20023368:	6862      	ldr	r2, [r4, #4]
2002336a:	6be0      	ldr	r0, [r4, #60]	@ 0x3c
2002336c:	f442 4200 	orr.w	r2, r2, #32768	@ 0x8000
20023370:	6062      	str	r2, [r4, #4]
20023372:	b938      	cbnz	r0, 20023384 <HAL_NAND_GET_ECC_RESULT+0x34>
20023374:	f894 002c 	ldrb.w	r0, [r4, #44]	@ 0x2c
20023378:	1d22      	adds	r2, r4, #4
2002337a:	0900      	lsrs	r0, r0, #4
2002337c:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
20023380:	f7ff bf8e 	b.w	200232a0 <HAL_NAND_CHECK_ECC>
20023384:	f5b1 7f00 	cmp.w	r1, #512	@ 0x200
20023388:	ea4f 1321 	mov.w	r3, r1, asr #4
2002338c:	db00      	blt.n	20023390 <HAL_NAND_GET_ECC_RESULT+0x40>
2002338e:	e7fe      	b.n	2002338e <HAL_NAND_GET_ECC_RESULT+0x3e>
20023390:	6801      	ldr	r1, [r0, #0]
20023392:	40d9      	lsrs	r1, r3
20023394:	f011 0f01 	tst.w	r1, #1
20023398:	bf18      	it	ne
2002339a:	4618      	movne	r0, r3
2002339c:	ea43 0302 	orr.w	r3, r3, r2
200233a0:	bf08      	it	eq
200233a2:	2000      	moveq	r0, #0
200233a4:	6063      	str	r3, [r4, #4]
200233a6:	e7d9      	b.n	2002335c <HAL_NAND_GET_ECC_RESULT+0xc>

200233a8 <HAL_NAND_EN_QUAL>:
200233a8:	b538      	push	{r3, r4, r5, lr}
200233aa:	460d      	mov	r5, r1
200233ac:	4604      	mov	r4, r0
200233ae:	b348      	cbz	r0, 20023404 <HAL_NAND_EN_QUAL+0x5c>
200233b0:	68c3      	ldr	r3, [r0, #12]
200233b2:	b33b      	cbz	r3, 20023404 <HAL_NAND_EN_QUAL+0x5c>
200233b4:	799a      	ldrb	r2, [r3, #6]
200233b6:	b10a      	cbz	r2, 200233bc <HAL_NAND_EN_QUAL+0x14>
200233b8:	7a1b      	ldrb	r3, [r3, #8]
200233ba:	b90b      	cbnz	r3, 200233c0 <HAL_NAND_EN_QUAL+0x18>
200233bc:	2000      	movs	r0, #0
200233be:	bd38      	pop	{r3, r4, r5, pc}
200233c0:	2101      	movs	r1, #1
200233c2:	f7ff f933 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200233c6:	68e3      	ldr	r3, [r4, #12]
200233c8:	2102      	movs	r1, #2
200233ca:	799a      	ldrb	r2, [r3, #6]
200233cc:	4620      	mov	r0, r4
200233ce:	f7ff fb72 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200233d2:	4620      	mov	r0, r4
200233d4:	f7ff f980 	bl	200226d8 <HAL_FLASH_READ32>
200233d8:	68e3      	ldr	r3, [r4, #12]
200233da:	7a1b      	ldrb	r3, [r3, #8]
200233dc:	b17d      	cbz	r5, 200233fe <HAL_NAND_EN_QUAL+0x56>
200233de:	ea43 0100 	orr.w	r1, r3, r0
200233e2:	4620      	mov	r0, r4
200233e4:	f7ff f91b 	bl	2002261e <HAL_FLASH_WRITE_WORD>
200233e8:	2101      	movs	r1, #1
200233ea:	4620      	mov	r0, r4
200233ec:	f7ff f91e 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200233f0:	68e3      	ldr	r3, [r4, #12]
200233f2:	2103      	movs	r1, #3
200233f4:	4620      	mov	r0, r4
200233f6:	799a      	ldrb	r2, [r3, #6]
200233f8:	f7ff fb5d 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200233fc:	e7de      	b.n	200233bc <HAL_NAND_EN_QUAL+0x14>
200233fe:	ea20 0103 	bic.w	r1, r0, r3
20023402:	e7ee      	b.n	200233e2 <HAL_NAND_EN_QUAL+0x3a>
20023404:	f04f 30ff 	mov.w	r0, #4294967295
20023408:	e7d9      	b.n	200233be <HAL_NAND_EN_QUAL+0x16>

2002340a <nand_clear_status>:
2002340a:	b538      	push	{r3, r4, r5, lr}
2002340c:	460d      	mov	r5, r1
2002340e:	2101      	movs	r1, #1
20023410:	4604      	mov	r4, r0
20023412:	f7ff f90b 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20023416:	2dc9      	cmp	r5, #201	@ 0xc9
20023418:	d001      	beq.n	2002341e <nand_clear_status+0x14>
2002341a:	2d01      	cmp	r5, #1
2002341c:	d109      	bne.n	20023432 <nand_clear_status+0x28>
2002341e:	2102      	movs	r1, #2
20023420:	4620      	mov	r0, r4
20023422:	f7ff f8fc 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20023426:	68e3      	ldr	r3, [r4, #12]
20023428:	2103      	movs	r1, #3
2002342a:	4620      	mov	r0, r4
2002342c:	795a      	ldrb	r2, [r3, #5]
2002342e:	f7ff fb42 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023432:	2100      	movs	r1, #0
20023434:	4620      	mov	r0, r4
20023436:	f7ff f8f2 	bl	2002261e <HAL_FLASH_WRITE_WORD>
2002343a:	68e3      	ldr	r3, [r4, #12]
2002343c:	2103      	movs	r1, #3
2002343e:	4620      	mov	r0, r4
20023440:	795a      	ldrb	r2, [r3, #5]
20023442:	f7ff fb38 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023446:	2000      	movs	r0, #0
20023448:	bd38      	pop	{r3, r4, r5, pc}

2002344a <HAL_NAND_PAGE_SIZE>:
2002344a:	b140      	cbz	r0, 2002345e <HAL_NAND_PAGE_SIZE+0x14>
2002344c:	f890 302c 	ldrb.w	r3, [r0, #44]	@ 0x2c
20023450:	f013 0f01 	tst.w	r3, #1
20023454:	bf14      	ite	ne
20023456:	f44f 5080 	movne.w	r0, #4096	@ 0x1000
2002345a:	f44f 6000 	moveq.w	r0, #2048	@ 0x800
2002345e:	4770      	bx	lr

20023460 <HAL_NAND_READ_WITHOOB>:
20023460:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20023464:	b085      	sub	sp, #20
20023466:	460e      	mov	r6, r1
20023468:	4691      	mov	r9, r2
2002346a:	461d      	mov	r5, r3
2002346c:	4604      	mov	r4, r0
2002346e:	9f0f      	ldr	r7, [sp, #60]	@ 0x3c
20023470:	b1b0      	cbz	r0, 200234a0 <HAL_NAND_READ_WITHOOB+0x40>
20023472:	68c3      	ldr	r3, [r0, #12]
20023474:	b1a3      	cbz	r3, 200234a0 <HAL_NAND_READ_WITHOOB+0x40>
20023476:	69c3      	ldr	r3, [r0, #28]
20023478:	b193      	cbz	r3, 200234a0 <HAL_NAND_READ_WITHOOB+0x40>
2002347a:	2f80      	cmp	r7, #128	@ 0x80
2002347c:	d810      	bhi.n	200234a0 <HAL_NAND_READ_WITHOOB+0x40>
2002347e:	f7ff ffe4 	bl	2002344a <HAL_NAND_PAGE_SIZE>
20023482:	f100 3aff 	add.w	sl, r0, #4294967295
20023486:	ea0a 0a01 	and.w	sl, sl, r1
2002348a:	eb0a 0305 	add.w	r3, sl, r5
2002348e:	4283      	cmp	r3, r0
20023490:	4680      	mov	r8, r0
20023492:	d907      	bls.n	200234a4 <HAL_NAND_READ_WITHOOB+0x44>
20023494:	2002      	movs	r0, #2
20023496:	6060      	str	r0, [r4, #4]
20023498:	2000      	movs	r0, #0
2002349a:	b005      	add	sp, #20
2002349c:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
200234a0:	2001      	movs	r0, #1
200234a2:	e7f8      	b.n	20023496 <HAL_NAND_READ_WITHOOB+0x36>
200234a4:	2300      	movs	r3, #0
200234a6:	6063      	str	r3, [r4, #4]
200234a8:	6923      	ldr	r3, [r4, #16]
200234aa:	f04f 0b00 	mov.w	fp, #0
200234ae:	428b      	cmp	r3, r1
200234b0:	bf98      	it	ls
200234b2:	1ace      	subls	r6, r1, r3
200234b4:	fbb6 f2f0 	udiv	r2, r6, r0
200234b8:	2104      	movs	r1, #4
200234ba:	4620      	mov	r0, r4
200234bc:	f7ff fafb 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200234c0:	2014      	movs	r0, #20
200234c2:	f7fe fa8b 	bl	200219dc <HAL_Delay_us_>
200234c6:	2101      	movs	r1, #1
200234c8:	4620      	mov	r0, r4
200234ca:	f7ff f8af 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200234ce:	2005      	movs	r0, #5
200234d0:	f7fe fa84 	bl	200219dc <HAL_Delay_us_>
200234d4:	68e2      	ldr	r2, [r4, #12]
200234d6:	2102      	movs	r1, #2
200234d8:	7912      	ldrb	r2, [r2, #4]
200234da:	4620      	mov	r0, r4
200234dc:	f7ff faeb 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200234e0:	4620      	mov	r0, r4
200234e2:	f7ff f8f9 	bl	200226d8 <HAL_FLASH_READ32>
200234e6:	07c1      	lsls	r1, r0, #31
200234e8:	d4f1      	bmi.n	200234ce <HAL_NAND_READ_WITHOOB+0x6e>
200234ea:	f1bb 0f00 	cmp.w	fp, #0
200234ee:	d102      	bne.n	200234f6 <HAL_NAND_READ_WITHOOB+0x96>
200234f0:	f04f 0b01 	mov.w	fp, #1
200234f4:	e7eb      	b.n	200234ce <HAL_NAND_READ_WITHOOB+0x6e>
200234f6:	4620      	mov	r0, r4
200234f8:	f7ff ff2a 	bl	20023350 <HAL_NAND_GET_ECC_RESULT>
200234fc:	b110      	cbz	r0, 20023504 <HAL_NAND_READ_WITHOOB+0xa4>
200234fe:	f440 4000 	orr.w	r0, r0, #32768	@ 0x8000
20023502:	e7c8      	b.n	20023496 <HAL_NAND_READ_WITHOOB+0x36>
20023504:	f894 2028 	ldrb.w	r2, [r4, #40]	@ 0x28
20023508:	68e3      	ldr	r3, [r4, #12]
2002350a:	bbb2      	cbnz	r2, 2002357a <HAL_NAND_READ_WITHOOB+0x11a>
2002350c:	f893 1046 	ldrb.w	r1, [r3, #70]	@ 0x46
20023510:	4620      	mov	r0, r4
20023512:	f7ff f833 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
20023516:	68e0      	ldr	r0, [r4, #12]
20023518:	f990 c04e 	ldrsb.w	ip, [r0, #78]	@ 0x4e
2002351c:	f990 304a 	ldrsb.w	r3, [r0, #74]	@ 0x4a
20023520:	f990 2049 	ldrsb.w	r2, [r0, #73]	@ 0x49
20023524:	f990 1048 	ldrsb.w	r1, [r0, #72]	@ 0x48
20023528:	f8cd c00c 	str.w	ip, [sp, #12]
2002352c:	f990 c04d 	ldrsb.w	ip, [r0, #77]	@ 0x4d
20023530:	f8cd c008 	str.w	ip, [sp, #8]
20023534:	f990 c04c 	ldrsb.w	ip, [r0, #76]	@ 0x4c
20023538:	f8cd c004 	str.w	ip, [sp, #4]
2002353c:	f990 004b 	ldrsb.w	r0, [r0, #75]	@ 0x4b
20023540:	9000      	str	r0, [sp, #0]
20023542:	4620      	mov	r0, r4
20023544:	f7ff f825 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
20023548:	03b2      	lsls	r2, r6, #14
2002354a:	f8d4 b010 	ldr.w	fp, [r4, #16]
2002354e:	d504      	bpl.n	2002355a <HAL_NAND_READ_WITHOOB+0xfa>
20023550:	f894 202f 	ldrb.w	r2, [r4, #47]	@ 0x2f
20023554:	b10a      	cbz	r2, 2002355a <HAL_NAND_READ_WITHOOB+0xfa>
20023556:	f44b 5b80 	orr.w	fp, fp, #4096	@ 0x1000
2002355a:	ea49 0205 	orr.w	r2, r9, r5
2002355e:	ea42 020a 	orr.w	r2, r2, sl
20023562:	0793      	lsls	r3, r2, #30
20023564:	d102      	bne.n	2002356c <HAL_NAND_READ_WITHOOB+0x10c>
20023566:	1e6a      	subs	r2, r5, #1
20023568:	2afe      	cmp	r2, #254	@ 0xfe
2002356a:	d821      	bhi.n	200235b0 <HAL_NAND_READ_WITHOOB+0x150>
2002356c:	462a      	mov	r2, r5
2002356e:	4648      	mov	r0, r9
20023570:	eb0b 010a 	add.w	r1, fp, sl
20023574:	f002 ff5d 	bl	20026432 <memcpy>
20023578:	e01d      	b.n	200235b6 <HAL_NAND_READ_WITHOOB+0x156>
2002357a:	f893 106a 	ldrb.w	r1, [r3, #106]	@ 0x6a
2002357e:	4620      	mov	r0, r4
20023580:	f7fe fffc 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
20023584:	68e0      	ldr	r0, [r4, #12]
20023586:	f990 c072 	ldrsb.w	ip, [r0, #114]	@ 0x72
2002358a:	f990 306e 	ldrsb.w	r3, [r0, #110]	@ 0x6e
2002358e:	f990 206d 	ldrsb.w	r2, [r0, #109]	@ 0x6d
20023592:	f990 106c 	ldrsb.w	r1, [r0, #108]	@ 0x6c
20023596:	f8cd c00c 	str.w	ip, [sp, #12]
2002359a:	f990 c071 	ldrsb.w	ip, [r0, #113]	@ 0x71
2002359e:	f8cd c008 	str.w	ip, [sp, #8]
200235a2:	f990 c070 	ldrsb.w	ip, [r0, #112]	@ 0x70
200235a6:	f8cd c004 	str.w	ip, [sp, #4]
200235aa:	f990 006f 	ldrsb.w	r0, [r0, #111]	@ 0x6f
200235ae:	e7c7      	b.n	20023540 <HAL_NAND_READ_WITHOOB+0xe0>
200235b0:	f1b9 0f00 	cmp.w	r9, #0
200235b4:	d1da      	bne.n	2002356c <HAL_NAND_READ_WITHOOB+0x10c>
200235b6:	9b0e      	ldr	r3, [sp, #56]	@ 0x38
200235b8:	b12b      	cbz	r3, 200235c6 <HAL_NAND_READ_WITHOOB+0x166>
200235ba:	463a      	mov	r2, r7
200235bc:	4618      	mov	r0, r3
200235be:	eb0b 0108 	add.w	r1, fp, r8
200235c2:	f002 ff36 	bl	20026432 <memcpy>
200235c6:	1978      	adds	r0, r7, r5
200235c8:	e767      	b.n	2002349a <HAL_NAND_READ_WITHOOB+0x3a>

200235ca <HAL_NAND_BLOCK_SIZE>:
200235ca:	b508      	push	{r3, lr}
200235cc:	4602      	mov	r2, r0
200235ce:	f7ff ff3c 	bl	2002344a <HAL_NAND_PAGE_SIZE>
200235d2:	b128      	cbz	r0, 200235e0 <HAL_NAND_BLOCK_SIZE+0x16>
200235d4:	f892 302c 	ldrb.w	r3, [r2, #44]	@ 0x2c
200235d8:	079b      	lsls	r3, r3, #30
200235da:	bf4c      	ite	mi
200235dc:	01c0      	lslmi	r0, r0, #7
200235de:	0180      	lslpl	r0, r0, #6
200235e0:	bd08      	pop	{r3, pc}

200235e2 <HAL_NAND_GET_BADBLK>:
200235e2:	b51f      	push	{r0, r1, r2, r3, r4, lr}
200235e4:	4604      	mov	r4, r0
200235e6:	b910      	cbnz	r0, 200235ee <HAL_NAND_GET_BADBLK+0xc>
200235e8:	2000      	movs	r0, #0
200235ea:	b004      	add	sp, #16
200235ec:	bd10      	pop	{r4, pc}
200235ee:	6a03      	ldr	r3, [r0, #32]
200235f0:	2b00      	cmp	r3, #0
200235f2:	d0f9      	beq.n	200235e8 <HAL_NAND_GET_BADBLK+0x6>
200235f4:	f7ff ffe9 	bl	200235ca <HAL_NAND_BLOCK_SIZE>
200235f8:	2304      	movs	r3, #4
200235fa:	9301      	str	r3, [sp, #4]
200235fc:	ab03      	add	r3, sp, #12
200235fe:	9300      	str	r3, [sp, #0]
20023600:	2300      	movs	r3, #0
20023602:	4341      	muls	r1, r0
20023604:	461a      	mov	r2, r3
20023606:	4620      	mov	r0, r4
20023608:	f7ff ff2a 	bl	20023460 <HAL_NAND_READ_WITHOOB>
2002360c:	b140      	cbz	r0, 20023620 <HAL_NAND_GET_BADBLK+0x3e>
2002360e:	f89d 300c 	ldrb.w	r3, [sp, #12]
20023612:	2bff      	cmp	r3, #255	@ 0xff
20023614:	d0e8      	beq.n	200235e8 <HAL_NAND_GET_BADBLK+0x6>
20023616:	9803      	ldr	r0, [sp, #12]
20023618:	2800      	cmp	r0, #0
2002361a:	bf08      	it	eq
2002361c:	2001      	moveq	r0, #1
2002361e:	e7e4      	b.n	200235ea <HAL_NAND_GET_BADBLK+0x8>
20023620:	2001      	movs	r0, #1
20023622:	e7e2      	b.n	200235ea <HAL_NAND_GET_BADBLK+0x8>

20023624 <HAL_QSPIEX_WRITE_PAGE>:
20023624:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20023628:	b099      	sub	sp, #100	@ 0x64
2002362a:	4604      	mov	r4, r0
2002362c:	460e      	mov	r6, r1
2002362e:	4691      	mov	r9, r2
20023630:	f7ff fd20 	bl	20023074 <flash_handle_valid>
20023634:	b318      	cbz	r0, 2002367e <HAL_QSPIEX_WRITE_PAGE+0x5a>
20023636:	2b00      	cmp	r3, #0
20023638:	f000 80d7 	beq.w	200237ea <HAL_QSPIEX_WRITE_PAGE+0x1c6>
2002363c:	f5b3 7f80 	cmp.w	r3, #256	@ 0x100
20023640:	bf28      	it	cs
20023642:	f44f 7380 	movcs.w	r3, #256	@ 0x100
20023646:	68a1      	ldr	r1, [r4, #8]
20023648:	461d      	mov	r5, r3
2002364a:	6962      	ldr	r2, [r4, #20]
2002364c:	f894 3028 	ldrb.w	r3, [r4, #40]	@ 0x28
20023650:	2900      	cmp	r1, #0
20023652:	d03b      	beq.n	200236cc <HAL_QSPIEX_WRITE_PAGE+0xa8>
20023654:	f1b2 7f80 	cmp.w	r2, #16777216	@ 0x1000000
20023658:	d914      	bls.n	20023684 <HAL_QSPIEX_WRITE_PAGE+0x60>
2002365a:	2b02      	cmp	r3, #2
2002365c:	bf14      	ite	ne
2002365e:	2727      	movne	r7, #39	@ 0x27
20023660:	2728      	moveq	r7, #40	@ 0x28
20023662:	4639      	mov	r1, r7
20023664:	4620      	mov	r0, r4
20023666:	f7ff f9ff 	bl	20022a68 <HAL_FLASH_PRE_CMD>
2002366a:	4649      	mov	r1, r9
2002366c:	462b      	mov	r3, r5
2002366e:	2201      	movs	r2, #1
20023670:	4620      	mov	r0, r4
20023672:	f7ff fd07 	bl	20023084 <HAL_FLASH_DMA_START>
20023676:	4601      	mov	r1, r0
20023678:	b148      	cbz	r0, 2002368e <HAL_QSPIEX_WRITE_PAGE+0x6a>
2002367a:	2500      	movs	r5, #0
2002367c:	4628      	mov	r0, r5
2002367e:	b019      	add	sp, #100	@ 0x64
20023680:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
20023684:	2b02      	cmp	r3, #2
20023686:	bf14      	ite	ne
20023688:	2716      	movne	r7, #22
2002368a:	2717      	moveq	r7, #23
2002368c:	e7e9      	b.n	20023662 <HAL_QSPIEX_WRITE_PAGE+0x3e>
2002368e:	4632      	mov	r2, r6
20023690:	4620      	mov	r0, r4
20023692:	f7ff fa10 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023696:	2101      	movs	r1, #1
20023698:	4620      	mov	r0, r4
2002369a:	f7fe ffd1 	bl	20022640 <HAL_FLASH_WRITE_DLEN2>
2002369e:	2301      	movs	r3, #1
200236a0:	4632      	mov	r2, r6
200236a2:	9300      	str	r3, [sp, #0]
200236a4:	4639      	mov	r1, r7
200236a6:	2302      	movs	r3, #2
200236a8:	4620      	mov	r0, r4
200236aa:	f7ff fa37 	bl	20022b1c <HAL_FLASH_ISSUE_CMD_SEQ>
200236ae:	2800      	cmp	r0, #0
200236b0:	d1e3      	bne.n	2002367a <HAL_QSPIEX_WRITE_PAGE+0x56>
200236b2:	f44f 717a 	mov.w	r1, #1000	@ 0x3e8
200236b6:	4620      	mov	r0, r4
200236b8:	f7ff fd34 	bl	20023124 <HAL_FLASH_DMA_WAIT_DONE>
200236bc:	2800      	cmp	r0, #0
200236be:	d1dc      	bne.n	2002367a <HAL_QSPIEX_WRITE_PAGE+0x56>
200236c0:	6822      	ldr	r2, [r4, #0]
200236c2:	6813      	ldr	r3, [r2, #0]
200236c4:	f023 0320 	bic.w	r3, r3, #32
200236c8:	6013      	str	r3, [r2, #0]
200236ca:	e7d7      	b.n	2002367c <HAL_QSPIEX_WRITE_PAGE+0x58>
200236cc:	f1b2 7f80 	cmp.w	r2, #16777216	@ 0x1000000
200236d0:	f240 8082 	bls.w	200237d8 <HAL_QSPIEX_WRITE_PAGE+0x1b4>
200236d4:	2b02      	cmp	r3, #2
200236d6:	bf14      	ite	ne
200236d8:	2327      	movne	r3, #39	@ 0x27
200236da:	2328      	moveq	r3, #40	@ 0x28
200236dc:	462f      	mov	r7, r5
200236de:	f04f 0800 	mov.w	r8, #0
200236e2:	9303      	str	r3, [sp, #12]
200236e4:	f64f 7afc 	movw	sl, #65532	@ 0xfffc
200236e8:	2f40      	cmp	r7, #64	@ 0x40
200236ea:	bfd4      	ite	le
200236ec:	ea0a 0a07 	andle.w	sl, sl, r7
200236f0:	f00a 0a40 	andgt.w	sl, sl, #64	@ 0x40
200236f4:	f1ba 0f00 	cmp.w	sl, #0
200236f8:	d03f      	beq.n	2002377a <HAL_QSPIEX_WRITE_PAGE+0x156>
200236fa:	2200      	movs	r2, #0
200236fc:	4620      	mov	r0, r4
200236fe:	4611      	mov	r1, r2
20023700:	f7ff f9d9 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023704:	eb09 0308 	add.w	r3, r9, r8
20023708:	f10d 0c20 	add.w	ip, sp, #32
2002370c:	f103 0e40 	add.w	lr, r3, #64	@ 0x40
20023710:	4662      	mov	r2, ip
20023712:	6818      	ldr	r0, [r3, #0]
20023714:	6859      	ldr	r1, [r3, #4]
20023716:	3308      	adds	r3, #8
20023718:	c203      	stmia	r2!, {r0, r1}
2002371a:	4573      	cmp	r3, lr
2002371c:	4694      	mov	ip, r2
2002371e:	d1f7      	bne.n	20023710 <HAL_QSPIEX_WRITE_PAGE+0xec>
20023720:	f04f 0b00 	mov.w	fp, #0
20023724:	ea4f 02aa 	mov.w	r2, sl, asr #2
20023728:	ab08      	add	r3, sp, #32
2002372a:	f853 1b04 	ldr.w	r1, [r3], #4
2002372e:	4620      	mov	r0, r4
20023730:	9205      	str	r2, [sp, #20]
20023732:	9304      	str	r3, [sp, #16]
20023734:	f7fe ff73 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20023738:	9a05      	ldr	r2, [sp, #20]
2002373a:	f10b 0b01 	add.w	fp, fp, #1
2002373e:	4593      	cmp	fp, r2
20023740:	9b04      	ldr	r3, [sp, #16]
20023742:	d1f2      	bne.n	2002372a <HAL_QSPIEX_WRITE_PAGE+0x106>
20023744:	4651      	mov	r1, sl
20023746:	4620      	mov	r0, r4
20023748:	f7fe ff70 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
2002374c:	4620      	mov	r0, r4
2002374e:	9903      	ldr	r1, [sp, #12]
20023750:	eb06 0208 	add.w	r2, r6, r8
20023754:	f7ff f9af 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023758:	2101      	movs	r1, #1
2002375a:	4620      	mov	r0, r4
2002375c:	f7fe ff66 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20023760:	2200      	movs	r2, #0
20023762:	2102      	movs	r1, #2
20023764:	4620      	mov	r0, r4
20023766:	f7ff f9a6 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
2002376a:	4620      	mov	r0, r4
2002376c:	f7fe ffab 	bl	200226c6 <HAL_FLASH_IS_PROG_DONE>
20023770:	2800      	cmp	r0, #0
20023772:	d0f1      	beq.n	20023758 <HAL_QSPIEX_WRITE_PAGE+0x134>
20023774:	eba7 070a 	sub.w	r7, r7, sl
20023778:	44d0      	add	r8, sl
2002377a:	1e7b      	subs	r3, r7, #1
2002377c:	2b02      	cmp	r3, #2
2002377e:	d830      	bhi.n	200237e2 <HAL_QSPIEX_WRITE_PAGE+0x1be>
20023780:	6923      	ldr	r3, [r4, #16]
20023782:	4446      	add	r6, r8
20023784:	4333      	orrs	r3, r6
20023786:	681b      	ldr	r3, [r3, #0]
20023788:	463a      	mov	r2, r7
2002378a:	eb09 0108 	add.w	r1, r9, r8
2002378e:	a807      	add	r0, sp, #28
20023790:	9307      	str	r3, [sp, #28]
20023792:	f002 fe4e 	bl	20026432 <memcpy>
20023796:	2200      	movs	r2, #0
20023798:	4620      	mov	r0, r4
2002379a:	4611      	mov	r1, r2
2002379c:	f7ff f98b 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200237a0:	9907      	ldr	r1, [sp, #28]
200237a2:	4620      	mov	r0, r4
200237a4:	f7fe ff3b 	bl	2002261e <HAL_FLASH_WRITE_WORD>
200237a8:	2104      	movs	r1, #4
200237aa:	4620      	mov	r0, r4
200237ac:	f7fe ff3e 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200237b0:	4632      	mov	r2, r6
200237b2:	4620      	mov	r0, r4
200237b4:	9903      	ldr	r1, [sp, #12]
200237b6:	f7ff f97e 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200237ba:	2101      	movs	r1, #1
200237bc:	4620      	mov	r0, r4
200237be:	f7fe ff35 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200237c2:	2200      	movs	r2, #0
200237c4:	2102      	movs	r1, #2
200237c6:	4620      	mov	r0, r4
200237c8:	f7ff f975 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
200237cc:	4620      	mov	r0, r4
200237ce:	f7fe ff7a 	bl	200226c6 <HAL_FLASH_IS_PROG_DONE>
200237d2:	2800      	cmp	r0, #0
200237d4:	d0f1      	beq.n	200237ba <HAL_QSPIEX_WRITE_PAGE+0x196>
200237d6:	e751      	b.n	2002367c <HAL_QSPIEX_WRITE_PAGE+0x58>
200237d8:	2b02      	cmp	r3, #2
200237da:	bf14      	ite	ne
200237dc:	2316      	movne	r3, #22
200237de:	2317      	moveq	r3, #23
200237e0:	e77c      	b.n	200236dc <HAL_QSPIEX_WRITE_PAGE+0xb8>
200237e2:	2f00      	cmp	r7, #0
200237e4:	f73f af7e 	bgt.w	200236e4 <HAL_QSPIEX_WRITE_PAGE+0xc0>
200237e8:	e748      	b.n	2002367c <HAL_QSPIEX_WRITE_PAGE+0x58>
200237ea:	4618      	mov	r0, r3
200237ec:	e747      	b.n	2002367e <HAL_QSPIEX_WRITE_PAGE+0x5a>

200237ee <HAL_QSPIEX_SECT_ERASE>:
200237ee:	b573      	push	{r0, r1, r4, r5, r6, lr}
200237f0:	4604      	mov	r4, r0
200237f2:	460d      	mov	r5, r1
200237f4:	f7ff fc3e 	bl	20023074 <flash_handle_valid>
200237f8:	b1e8      	cbz	r0, 20023836 <HAL_QSPIEX_SECT_ERASE+0x48>
200237fa:	6963      	ldr	r3, [r4, #20]
200237fc:	460a      	mov	r2, r1
200237fe:	f1b3 7f80 	cmp.w	r3, #16777216	@ 0x1000000
20023802:	f04f 0100 	mov.w	r1, #0
20023806:	4620      	mov	r0, r4
20023808:	bf94      	ite	ls
2002380a:	261b      	movls	r6, #27
2002380c:	2629      	movhi	r6, #41	@ 0x29
2002380e:	f7ff f952 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023812:	2101      	movs	r1, #1
20023814:	4620      	mov	r0, r4
20023816:	f7fe ff13 	bl	20022640 <HAL_FLASH_WRITE_DLEN2>
2002381a:	2301      	movs	r3, #1
2002381c:	462a      	mov	r2, r5
2002381e:	9300      	str	r3, [sp, #0]
20023820:	4631      	mov	r1, r6
20023822:	2302      	movs	r3, #2
20023824:	4620      	mov	r0, r4
20023826:	f7ff f979 	bl	20022b1c <HAL_FLASH_ISSUE_CMD_SEQ>
2002382a:	3800      	subs	r0, #0
2002382c:	bf18      	it	ne
2002382e:	2001      	movne	r0, #1
20023830:	4240      	negs	r0, r0
20023832:	b002      	add	sp, #8
20023834:	bd70      	pop	{r4, r5, r6, pc}
20023836:	f04f 30ff 	mov.w	r0, #4294967295
2002383a:	e7fa      	b.n	20023832 <HAL_QSPIEX_SECT_ERASE+0x44>

2002383c <HAL_QSPI_GET_SRC_CLK>:
2002383c:	b508      	push	{r3, lr}
2002383e:	b318      	cbz	r0, 20023888 <HAL_QSPI_GET_SRC_CLK+0x4c>
20023840:	6803      	ldr	r3, [r0, #0]
20023842:	4a12      	ldr	r2, [pc, #72]	@ (2002388c <HAL_QSPI_GET_SRC_CLK+0x50>)
20023844:	4293      	cmp	r3, r2
20023846:	d010      	beq.n	2002386a <HAL_QSPI_GET_SRC_CLK+0x2e>
20023848:	f502 5280 	add.w	r2, r2, #4096	@ 0x1000
2002384c:	4293      	cmp	r3, r2
2002384e:	d00e      	beq.n	2002386e <HAL_QSPI_GET_SRC_CLK+0x32>
20023850:	f502 5280 	add.w	r2, r2, #4096	@ 0x1000
20023854:	4293      	cmp	r3, r2
20023856:	d117      	bne.n	20023888 <HAL_QSPI_GET_SRC_CLK+0x4c>
20023858:	2008      	movs	r0, #8
2002385a:	f000 ff61 	bl	20024720 <HAL_RCC_HCPU_GetClockSrc>
2002385e:	2802      	cmp	r0, #2
20023860:	d107      	bne.n	20023872 <HAL_QSPI_GET_SRC_CLK+0x36>
20023862:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
20023866:	f000 bf9f 	b.w	200247a8 <HAL_RCC_HCPU_GetDLL2Freq>
2002386a:	2004      	movs	r0, #4
2002386c:	e7f5      	b.n	2002385a <HAL_QSPI_GET_SRC_CLK+0x1e>
2002386e:	2006      	movs	r0, #6
20023870:	e7f3      	b.n	2002385a <HAL_QSPI_GET_SRC_CLK+0x1e>
20023872:	2803      	cmp	r0, #3
20023874:	d103      	bne.n	2002387e <HAL_QSPI_GET_SRC_CLK+0x42>
20023876:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
2002387a:	f000 bf98 	b.w	200247ae <HAL_RCC_HCPU_GetDLL3Freq>
2002387e:	2001      	movs	r0, #1
20023880:	e8bd 4008 	ldmia.w	sp!, {r3, lr}
20023884:	f000 bfee 	b.w	20024864 <HAL_RCC_GetSysCLKFreq>
20023888:	2000      	movs	r0, #0
2002388a:	bd08      	pop	{r3, pc}
2002388c:	50041000 	.word	0x50041000

20023890 <HAL_QSPI_GET_CLK>:
20023890:	b538      	push	{r3, r4, r5, lr}
20023892:	4605      	mov	r5, r0
20023894:	b908      	cbnz	r0, 2002389a <HAL_QSPI_GET_CLK+0xa>
20023896:	2000      	movs	r0, #0
20023898:	bd38      	pop	{r3, r4, r5, pc}
2002389a:	f7fe ff2c 	bl	200226f6 <HAL_FLASH_GET_DIV>
2002389e:	4604      	mov	r4, r0
200238a0:	2800      	cmp	r0, #0
200238a2:	d0f8      	beq.n	20023896 <HAL_QSPI_GET_CLK+0x6>
200238a4:	4628      	mov	r0, r5
200238a6:	f7ff ffc9 	bl	2002383c <HAL_QSPI_GET_SRC_CLK>
200238aa:	fbb0 f0f4 	udiv	r0, r0, r4
200238ae:	e7f3      	b.n	20023898 <HAL_QSPI_GET_CLK+0x8>

200238b0 <HAL_QSPI_READ_ID>:
200238b0:	b138      	cbz	r0, 200238c2 <HAL_QSPI_READ_ID+0x12>
200238b2:	f890 302b 	ldrb.w	r3, [r0, #43]	@ 0x2b
200238b6:	b113      	cbz	r3, 200238be <HAL_QSPI_READ_ID+0xe>
200238b8:	2100      	movs	r1, #0
200238ba:	f7ff bc59 	b.w	20023170 <nand_read_id>
200238be:	f7ff ba50 	b.w	20022d62 <HAL_FLASH_GET_NOR_ID>
200238c2:	20ff      	movs	r0, #255	@ 0xff
200238c4:	4770      	bx	lr

200238c6 <HAL_NOR_CFG_DTR>:
200238c6:	b57f      	push	{r0, r1, r2, r3, r4, r5, r6, lr}
200238c8:	4604      	mov	r4, r0
200238ca:	460a      	mov	r2, r1
200238cc:	b351      	cbz	r1, 20023924 <HAL_NOR_CFG_DTR+0x5e>
200238ce:	68c5      	ldr	r5, [r0, #12]
200238d0:	f895 31ff 	ldrb.w	r3, [r5, #511]	@ 0x1ff
200238d4:	2b00      	cmp	r3, #0
200238d6:	d03b      	beq.n	20023950 <HAL_NOR_CFG_DTR+0x8a>
200238d8:	f890 3028 	ldrb.w	r3, [r0, #40]	@ 0x28
200238dc:	b3c3      	cbz	r3, 20023950 <HAL_NOR_CFG_DTR+0x8a>
200238de:	f995 6207 	ldrsb.w	r6, [r5, #519]	@ 0x207
200238e2:	f995 2202 	ldrsb.w	r2, [r5, #514]	@ 0x202
200238e6:	f995 3203 	ldrsb.w	r3, [r5, #515]	@ 0x203
200238ea:	f995 1201 	ldrsb.w	r1, [r5, #513]	@ 0x201
200238ee:	9603      	str	r6, [sp, #12]
200238f0:	f995 6206 	ldrsb.w	r6, [r5, #518]	@ 0x206
200238f4:	9602      	str	r6, [sp, #8]
200238f6:	f995 6205 	ldrsb.w	r6, [r5, #517]	@ 0x205
200238fa:	9601      	str	r6, [sp, #4]
200238fc:	f995 5204 	ldrsb.w	r5, [r5, #516]	@ 0x204
20023900:	9500      	str	r5, [sp, #0]
20023902:	f7fe fe46 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
20023906:	68e3      	ldr	r3, [r4, #12]
20023908:	4620      	mov	r0, r4
2002390a:	f893 11ff 	ldrb.w	r1, [r3, #511]	@ 0x1ff
2002390e:	f7fe fe35 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
20023912:	2101      	movs	r1, #1
20023914:	4620      	mov	r0, r4
20023916:	f894 202d 	ldrb.w	r2, [r4, #45]	@ 0x2d
2002391a:	f7fe fffa 	bl	20022912 <HAL_MPI_CFG_DTR>
2002391e:	2000      	movs	r0, #0
20023920:	b004      	add	sp, #16
20023922:	bd70      	pop	{r4, r5, r6, pc}
20023924:	f7fe fff5 	bl	20022912 <HAL_MPI_CFG_DTR>
20023928:	6963      	ldr	r3, [r4, #20]
2002392a:	f894 1028 	ldrb.w	r1, [r4, #40]	@ 0x28
2002392e:	f1b3 7f80 	cmp.w	r3, #16777216	@ 0x1000000
20023932:	d906      	bls.n	20023942 <HAL_NOR_CFG_DTR+0x7c>
20023934:	b919      	cbnz	r1, 2002393e <HAL_NOR_CFG_DTR+0x78>
20023936:	4620      	mov	r0, r4
20023938:	f7ff f859 	bl	200229ee <HAL_FLASH_CONFIG_FULL_AHB_READ>
2002393c:	e7ef      	b.n	2002391e <HAL_NOR_CFG_DTR+0x58>
2002393e:	2101      	movs	r1, #1
20023940:	e7f9      	b.n	20023936 <HAL_NOR_CFG_DTR+0x70>
20023942:	b919      	cbnz	r1, 2002394c <HAL_NOR_CFG_DTR+0x86>
20023944:	4620      	mov	r0, r4
20023946:	f7ff f80e 	bl	20022966 <HAL_FLASH_CONFIG_AHB_READ>
2002394a:	e7e8      	b.n	2002391e <HAL_NOR_CFG_DTR+0x58>
2002394c:	2101      	movs	r1, #1
2002394e:	e7f9      	b.n	20023944 <HAL_NOR_CFG_DTR+0x7e>
20023950:	2001      	movs	r0, #1
20023952:	e7e5      	b.n	20023920 <HAL_NOR_CFG_DTR+0x5a>

20023954 <HAL_FLASH_Init>:
20023954:	e92d 43f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, lr}
20023958:	460e      	mov	r6, r1
2002395a:	4690      	mov	r8, r2
2002395c:	461f      	mov	r7, r3
2002395e:	4604      	mov	r4, r0
20023960:	b087      	sub	sp, #28
20023962:	2800      	cmp	r0, #0
20023964:	f000 80e5 	beq.w	20023b32 <HAL_FLASH_Init+0x1de>
20023968:	2900      	cmp	r1, #0
2002396a:	f000 80e2 	beq.w	20023b32 <HAL_FLASH_Init+0x1de>
2002396e:	f7fe fde3 	bl	20022538 <HAL_QSPI_Init>
20023972:	6820      	ldr	r0, [r4, #0]
20023974:	f7ff fb84 	bl	20023080 <HAL_GET_FLASH_MID>
20023978:	6933      	ldr	r3, [r6, #16]
2002397a:	2100      	movs	r1, #0
2002397c:	f884 3044 	strb.w	r3, [r4, #68]	@ 0x44
20023980:	68b3      	ldr	r3, [r6, #8]
20023982:	4605      	mov	r5, r0
20023984:	64a3      	str	r3, [r4, #72]	@ 0x48
20023986:	68f3      	ldr	r3, [r6, #12]
20023988:	f884 102c 	strb.w	r1, [r4, #44]	@ 0x2c
2002398c:	051b      	lsls	r3, r3, #20
2002398e:	64e3      	str	r3, [r4, #76]	@ 0x4c
20023990:	2302      	movs	r3, #2
20023992:	f884 3046 	strb.w	r3, [r4, #70]	@ 0x46
20023996:	6933      	ldr	r3, [r6, #16]
20023998:	f8c4 8008 	str.w	r8, [r4, #8]
2002399c:	1e5a      	subs	r2, r3, #1
2002399e:	4253      	negs	r3, r2
200239a0:	4153      	adcs	r3, r2
200239a2:	f884 302b 	strb.w	r3, [r4, #43]	@ 0x2b
200239a6:	f1b8 0f00 	cmp.w	r8, #0
200239aa:	d058      	beq.n	20023a5e <HAL_FLASH_Init+0x10a>
200239ac:	2f00      	cmp	r7, #0
200239ae:	d056      	beq.n	20023a5e <HAL_FLASH_Init+0x10a>
200239b0:	683b      	ldr	r3, [r7, #0]
200239b2:	f8c8 3000 	str.w	r3, [r8]
200239b6:	68a3      	ldr	r3, [r4, #8]
200239b8:	68fa      	ldr	r2, [r7, #12]
200239ba:	605a      	str	r2, [r3, #4]
200239bc:	2210      	movs	r2, #16
200239be:	68a3      	ldr	r3, [r4, #8]
200239c0:	609a      	str	r2, [r3, #8]
200239c2:	2280      	movs	r2, #128	@ 0x80
200239c4:	68a3      	ldr	r3, [r4, #8]
200239c6:	60d9      	str	r1, [r3, #12]
200239c8:	68a3      	ldr	r3, [r4, #8]
200239ca:	611a      	str	r2, [r3, #16]
200239cc:	f44f 5280 	mov.w	r2, #4096	@ 0x1000
200239d0:	68a3      	ldr	r3, [r4, #8]
200239d2:	6159      	str	r1, [r3, #20]
200239d4:	68a3      	ldr	r3, [r4, #8]
200239d6:	6199      	str	r1, [r3, #24]
200239d8:	68a3      	ldr	r3, [r4, #8]
200239da:	61d9      	str	r1, [r3, #28]
200239dc:	68a3      	ldr	r3, [r4, #8]
200239de:	621a      	str	r2, [r3, #32]
200239e0:	68a3      	ldr	r3, [r4, #8]
200239e2:	6259      	str	r1, [r3, #36]	@ 0x24
200239e4:	b1c0      	cbz	r0, 20023a18 <HAL_FLASH_Init+0xc4>
200239e6:	f06f 437f 	mvn.w	r3, #4278190080	@ 0xff000000
200239ea:	4298      	cmp	r0, r3
200239ec:	d014      	beq.n	20023a18 <HAL_FLASH_Init+0xc4>
200239ee:	2701      	movs	r7, #1
200239f0:	f894 302b 	ldrb.w	r3, [r4, #43]	@ 0x2b
200239f4:	2b00      	cmp	r3, #0
200239f6:	d13d      	bne.n	20023a74 <HAL_FLASH_Init+0x120>
200239f8:	2f00      	cmp	r7, #0
200239fa:	d15a      	bne.n	20023ab2 <HAL_FLASH_Init+0x15e>
200239fc:	4620      	mov	r0, r4
200239fe:	f7ff fb19 	bl	20023034 <HAL_FLASH_RELEASE_DPD>
20023a02:	4638      	mov	r0, r7
20023a04:	f7fe f841 	bl	20021a8a <HAL_Delay_us>
20023a08:	2032      	movs	r0, #50	@ 0x32
20023a0a:	f7fe f83e 	bl	20021a8a <HAL_Delay_us>
20023a0e:	4620      	mov	r0, r4
20023a10:	f7ff ff4e 	bl	200238b0 <HAL_QSPI_READ_ID>
20023a14:	4605      	mov	r5, r0
20023a16:	e04c      	b.n	20023ab2 <HAL_FLASH_Init+0x15e>
20023a18:	2101      	movs	r1, #1
20023a1a:	4620      	mov	r0, r4
20023a1c:	f7fe fe60 	bl	200226e0 <HAL_FLASH_SET_TXSLOT>
20023a20:	4baf      	ldr	r3, [pc, #700]	@ (20023ce0 <HAL_FLASH_Init+0x38c>)
20023a22:	69a2      	ldr	r2, [r4, #24]
20023a24:	4620      	mov	r0, r4
20023a26:	429a      	cmp	r2, r3
20023a28:	f04f 0200 	mov.w	r2, #0
20023a2c:	bf8c      	ite	hi
20023a2e:	2101      	movhi	r1, #1
20023a30:	4611      	movls	r1, r2
20023a32:	f7ff faab 	bl	20022f8c <HAL_QSPI_SET_CLK_INV>
20023a36:	4620      	mov	r0, r4
20023a38:	f89d 1038 	ldrb.w	r1, [sp, #56]	@ 0x38
20023a3c:	f7fe fe57 	bl	200226ee <HAL_FLASH_SET_CLK_rom>
20023a40:	f894 3045 	ldrb.w	r3, [r4, #69]	@ 0x45
20023a44:	b12b      	cbz	r3, 20023a52 <HAL_FLASH_Init+0xfe>
20023a46:	2b01      	cmp	r3, #1
20023a48:	d110      	bne.n	20023a6c <HAL_FLASH_Init+0x118>
20023a4a:	2100      	movs	r1, #0
20023a4c:	4620      	mov	r0, r4
20023a4e:	f7fe ff25 	bl	2002289c <HAL_FLASH_SET_DUAL_MODE>
20023a52:	2101      	movs	r1, #1
20023a54:	4620      	mov	r0, r4
20023a56:	f7fe feb0 	bl	200227ba <HAL_FLASH_ENABLE_QSPI>
20023a5a:	2700      	movs	r7, #0
20023a5c:	e7c8      	b.n	200239f0 <HAL_FLASH_Init+0x9c>
20023a5e:	2d00      	cmp	r5, #0
20023a60:	d0de      	beq.n	20023a20 <HAL_FLASH_Init+0xcc>
20023a62:	f06f 437f 	mvn.w	r3, #4278190080	@ 0xff000000
20023a66:	429d      	cmp	r5, r3
20023a68:	d1c1      	bne.n	200239ee <HAL_FLASH_Init+0x9a>
20023a6a:	e7d9      	b.n	20023a20 <HAL_FLASH_Init+0xcc>
20023a6c:	2b02      	cmp	r3, #2
20023a6e:	d1f0      	bne.n	20023a52 <HAL_FLASH_Init+0xfe>
20023a70:	2101      	movs	r1, #1
20023a72:	e7eb      	b.n	20023a4c <HAL_FLASH_Init+0xf8>
20023a74:	6822      	ldr	r2, [r4, #0]
20023a76:	2600      	movs	r6, #0
20023a78:	6893      	ldr	r3, [r2, #8]
20023a7a:	4631      	mov	r1, r6
20023a7c:	f043 7370 	orr.w	r3, r3, #62914560	@ 0x3c00000
20023a80:	6093      	str	r3, [r2, #8]
20023a82:	2301      	movs	r3, #1
20023a84:	4632      	mov	r2, r6
20023a86:	4620      	mov	r0, r4
20023a88:	e9cd 6303 	strd	r6, r3, [sp, #12]
20023a8c:	e9cd 6601 	strd	r6, r6, [sp, #4]
20023a90:	4633      	mov	r3, r6
20023a92:	9600      	str	r6, [sp, #0]
20023a94:	f7fe fe34 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20023a98:	4632      	mov	r2, r6
20023a9a:	21ff      	movs	r1, #255	@ 0xff
20023a9c:	4620      	mov	r0, r4
20023a9e:	f7fe fdea 	bl	20022676 <HAL_FLASH_SET_CMD>
20023aa2:	4630      	mov	r0, r6
20023aa4:	f7fd fff1 	bl	20021a8a <HAL_Delay_us>
20023aa8:	20c8      	movs	r0, #200	@ 0xc8
20023aaa:	f7fd ffee 	bl	20021a8a <HAL_Delay_us>
20023aae:	2f00      	cmp	r7, #0
20023ab0:	d0ad      	beq.n	20023a0e <HAL_FLASH_Init+0xba>
20023ab2:	f894 302b 	ldrb.w	r3, [r4, #43]	@ 0x2b
20023ab6:	b2ee      	uxtb	r6, r5
20023ab8:	f3c5 2807 	ubfx	r8, r5, #8, #8
20023abc:	6425      	str	r5, [r4, #64]	@ 0x40
20023abe:	f3c5 4507 	ubfx	r5, r5, #16, #8
20023ac2:	4642      	mov	r2, r8
20023ac4:	4629      	mov	r1, r5
20023ac6:	4630      	mov	r0, r6
20023ac8:	b3ab      	cbz	r3, 20023b36 <HAL_FLASH_Init+0x1e2>
20023aca:	f001 fa85 	bl	20024fd8 <spi_nand_get_cmd_by_id>
20023ace:	60e0      	str	r0, [r4, #12]
20023ad0:	bba0      	cbnz	r0, 20023b3c <HAL_FLASH_Init+0x1e8>
20023ad2:	f894 302b 	ldrb.w	r3, [r4, #43]	@ 0x2b
20023ad6:	b32b      	cbz	r3, 20023b24 <HAL_FLASH_Init+0x1d0>
20023ad8:	2108      	movs	r1, #8
20023ada:	4620      	mov	r0, r4
20023adc:	f7ff fb48 	bl	20023170 <nand_read_id>
20023ae0:	f3c0 2807 	ubfx	r8, r0, #8, #8
20023ae4:	f3c0 4507 	ubfx	r5, r0, #16, #8
20023ae8:	b2c6      	uxtb	r6, r0
20023aea:	6420      	str	r0, [r4, #64]	@ 0x40
20023aec:	4642      	mov	r2, r8
20023aee:	4629      	mov	r1, r5
20023af0:	4630      	mov	r0, r6
20023af2:	f001 fa71 	bl	20024fd8 <spi_nand_get_cmd_by_id>
20023af6:	60e0      	str	r0, [r4, #12]
20023af8:	bb00      	cbnz	r0, 20023b3c <HAL_FLASH_Init+0x1e8>
20023afa:	210f      	movs	r1, #15
20023afc:	4620      	mov	r0, r4
20023afe:	f7ff fb37 	bl	20023170 <nand_read_id>
20023b02:	f3c0 2807 	ubfx	r8, r0, #8, #8
20023b06:	f3c0 4507 	ubfx	r5, r0, #16, #8
20023b0a:	b2c6      	uxtb	r6, r0
20023b0c:	6420      	str	r0, [r4, #64]	@ 0x40
20023b0e:	4642      	mov	r2, r8
20023b10:	4629      	mov	r1, r5
20023b12:	4630      	mov	r0, r6
20023b14:	f001 fa60 	bl	20024fd8 <spi_nand_get_cmd_by_id>
20023b18:	60e0      	str	r0, [r4, #12]
20023b1a:	b978      	cbnz	r0, 20023b3c <HAL_FLASH_Init+0x1e8>
20023b1c:	f001 fa74 	bl	20025008 <spi_nand_get_default_ctable>
20023b20:	60e0      	str	r0, [r4, #12]
20023b22:	b958      	cbnz	r0, 20023b3c <HAL_FLASH_Init+0x1e8>
20023b24:	2100      	movs	r1, #0
20023b26:	4620      	mov	r0, r4
20023b28:	f7fe fe47 	bl	200227ba <HAL_FLASH_ENABLE_QSPI>
20023b2c:	2300      	movs	r3, #0
20023b2e:	e9c4 3312 	strd	r3, r3, [r4, #72]	@ 0x48
20023b32:	2001      	movs	r0, #1
20023b34:	e052      	b.n	20023bdc <HAL_FLASH_Init+0x288>
20023b36:	f001 f9f1 	bl	20024f1c <spi_flash_get_cmd_by_id>
20023b3a:	e7c8      	b.n	20023ace <HAL_FLASH_Init+0x17a>
20023b3c:	f894 302b 	ldrb.w	r3, [r4, #43]	@ 0x2b
20023b40:	4642      	mov	r2, r8
20023b42:	4629      	mov	r1, r5
20023b44:	4630      	mov	r0, r6
20023b46:	2b00      	cmp	r3, #0
20023b48:	d04b      	beq.n	20023be2 <HAL_FLASH_Init+0x28e>
20023b4a:	f001 fa6b 	bl	20025024 <spi_nand_get_size_by_id>
20023b4e:	4642      	mov	r2, r8
20023b50:	4629      	mov	r1, r5
20023b52:	4681      	mov	r9, r0
20023b54:	4630      	mov	r0, r6
20023b56:	f001 fa6f 	bl	20025038 <spi_nand_get_plane_select_flag>
20023b5a:	4642      	mov	r2, r8
20023b5c:	4629      	mov	r1, r5
20023b5e:	f884 002f 	strb.w	r0, [r4, #47]	@ 0x2f
20023b62:	4630      	mov	r0, r6
20023b64:	f001 fa71 	bl	2002504a <spi_nand_get_big_page_flag>
20023b68:	4642      	mov	r2, r8
20023b6a:	4629      	mov	r1, r5
20023b6c:	f884 002c 	strb.w	r0, [r4, #44]	@ 0x2c
20023b70:	4630      	mov	r0, r6
20023b72:	f001 fa73 	bl	2002505c <spi_nand_get_ecc_mode>
20023b76:	f894 302c 	ldrb.w	r3, [r4, #44]	@ 0x2c
20023b7a:	4642      	mov	r2, r8
20023b7c:	ea43 1300 	orr.w	r3, r3, r0, lsl #4
20023b80:	4629      	mov	r1, r5
20023b82:	4630      	mov	r0, r6
20023b84:	f884 302c 	strb.w	r3, [r4, #44]	@ 0x2c
20023b88:	f001 fa38 	bl	20024ffc <spi_nand_get_ext_cfg_by_id>
20023b8c:	63e0      	str	r0, [r4, #60]	@ 0x3c
20023b8e:	f1b9 0f00 	cmp.w	r9, #0
20023b92:	d003      	beq.n	20023b9c <HAL_FLASH_Init+0x248>
20023b94:	f8c4 904c 	str.w	r9, [r4, #76]	@ 0x4c
20023b98:	f8c4 9014 	str.w	r9, [r4, #20]
20023b9c:	f894 302b 	ldrb.w	r3, [r4, #43]	@ 0x2b
20023ba0:	2b00      	cmp	r3, #0
20023ba2:	d17d      	bne.n	20023ca0 <HAL_FLASH_Init+0x34c>
20023ba4:	2f00      	cmp	r7, #0
20023ba6:	d178      	bne.n	20023c9a <HAL_FLASH_Init+0x346>
20023ba8:	4620      	mov	r0, r4
20023baa:	f7ff f8f5 	bl	20022d98 <HAL_FLASH_CLR_PROTECT>
20023bae:	6963      	ldr	r3, [r4, #20]
20023bb0:	f1b3 7f80 	cmp.w	r3, #16777216	@ 0x1000000
20023bb4:	d945      	bls.n	20023c42 <HAL_FLASH_Init+0x2ee>
20023bb6:	463a      	mov	r2, r7
20023bb8:	2121      	movs	r1, #33	@ 0x21
20023bba:	4620      	mov	r0, r4
20023bbc:	f7fe ff7b 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023bc0:	f894 3028 	ldrb.w	r3, [r4, #40]	@ 0x28
20023bc4:	bb0b      	cbnz	r3, 20023c0a <HAL_FLASH_Init+0x2b6>
20023bc6:	4639      	mov	r1, r7
20023bc8:	4620      	mov	r0, r4
20023bca:	f884 702e 	strb.w	r7, [r4, #46]	@ 0x2e
20023bce:	f7ff f8bd 	bl	20022d4c <HAL_FLASH_FADDR_SET_QSPI>
20023bd2:	2107      	movs	r1, #7
20023bd4:	4620      	mov	r0, r4
20023bd6:	f7fe fe4a 	bl	2002286e <HAL_FLASH_SET_ROW_BOUNDARY>
20023bda:	2000      	movs	r0, #0
20023bdc:	b007      	add	sp, #28
20023bde:	e8bd 83f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, pc}
20023be2:	f001 f9af 	bl	20024f44 <spi_flash_get_size_by_id>
20023be6:	4642      	mov	r2, r8
20023be8:	4629      	mov	r1, r5
20023bea:	4681      	mov	r9, r0
20023bec:	4630      	mov	r0, r6
20023bee:	f001 f9bd 	bl	20024f6c <spi_flash_get_otp_base>
20023bf2:	4642      	mov	r2, r8
20023bf4:	63a0      	str	r0, [r4, #56]	@ 0x38
20023bf6:	4629      	mov	r1, r5
20023bf8:	4630      	mov	r0, r6
20023bfa:	f001 f967 	bl	20024ecc <spi_nor_get_ext_cfg_by_id>
20023bfe:	63e0      	str	r0, [r4, #60]	@ 0x3c
20023c00:	2800      	cmp	r0, #0
20023c02:	d0c4      	beq.n	20023b8e <HAL_FLASH_Init+0x23a>
20023c04:	6803      	ldr	r3, [r0, #0]
20023c06:	63a3      	str	r3, [r4, #56]	@ 0x38
20023c08:	e7c1      	b.n	20023b8e <HAL_FLASH_Init+0x23a>
20023c0a:	2101      	movs	r1, #1
20023c0c:	4620      	mov	r0, r4
20023c0e:	f7ff f89d 	bl	20022d4c <HAL_FLASH_FADDR_SET_QSPI>
20023c12:	f894 902e 	ldrb.w	r9, [r4, #46]	@ 0x2e
20023c16:	f1b9 0f01 	cmp.w	r9, #1
20023c1a:	d1da      	bne.n	20023bd2 <HAL_FLASH_Init+0x27e>
20023c1c:	4642      	mov	r2, r8
20023c1e:	4629      	mov	r1, r5
20023c20:	4630      	mov	r0, r6
20023c22:	f001 f999 	bl	20024f58 <spi_flash_is_support_dtr>
20023c26:	b120      	cbz	r0, 20023c32 <HAL_FLASH_Init+0x2de>
20023c28:	4649      	mov	r1, r9
20023c2a:	4620      	mov	r0, r4
20023c2c:	f7ff fe4b 	bl	200238c6 <HAL_NOR_CFG_DTR>
20023c30:	e7cf      	b.n	20023bd2 <HAL_FLASH_Init+0x27e>
20023c32:	463a      	mov	r2, r7
20023c34:	4639      	mov	r1, r7
20023c36:	4620      	mov	r0, r4
20023c38:	f7fe fe6b 	bl	20022912 <HAL_MPI_CFG_DTR>
20023c3c:	f884 702e 	strb.w	r7, [r4, #46]	@ 0x2e
20023c40:	e7c7      	b.n	20023bd2 <HAL_FLASH_Init+0x27e>
20023c42:	f894 3028 	ldrb.w	r3, [r4, #40]	@ 0x28
20023c46:	b933      	cbnz	r3, 20023c56 <HAL_FLASH_Init+0x302>
20023c48:	4639      	mov	r1, r7
20023c4a:	4620      	mov	r0, r4
20023c4c:	f884 702e 	strb.w	r7, [r4, #46]	@ 0x2e
20023c50:	f7ff f871 	bl	20022d36 <HAL_FLASH_SET_QUAL_SPI>
20023c54:	e7c1      	b.n	20023bda <HAL_FLASH_Init+0x286>
20023c56:	2101      	movs	r1, #1
20023c58:	4620      	mov	r0, r4
20023c5a:	f7ff f86c 	bl	20022d36 <HAL_FLASH_SET_QUAL_SPI>
20023c5e:	f894 902e 	ldrb.w	r9, [r4, #46]	@ 0x2e
20023c62:	f1b9 0f01 	cmp.w	r9, #1
20023c66:	d112      	bne.n	20023c8e <HAL_FLASH_Init+0x33a>
20023c68:	4642      	mov	r2, r8
20023c6a:	4629      	mov	r1, r5
20023c6c:	4630      	mov	r0, r6
20023c6e:	f001 f973 	bl	20024f58 <spi_flash_is_support_dtr>
20023c72:	b120      	cbz	r0, 20023c7e <HAL_FLASH_Init+0x32a>
20023c74:	4649      	mov	r1, r9
20023c76:	4620      	mov	r0, r4
20023c78:	f7ff fe25 	bl	200238c6 <HAL_NOR_CFG_DTR>
20023c7c:	e7ad      	b.n	20023bda <HAL_FLASH_Init+0x286>
20023c7e:	463a      	mov	r2, r7
20023c80:	4639      	mov	r1, r7
20023c82:	4620      	mov	r0, r4
20023c84:	f7fe fe45 	bl	20022912 <HAL_MPI_CFG_DTR>
20023c88:	f884 702e 	strb.w	r7, [r4, #46]	@ 0x2e
20023c8c:	e7a5      	b.n	20023bda <HAL_FLASH_Init+0x286>
20023c8e:	463a      	mov	r2, r7
20023c90:	4639      	mov	r1, r7
20023c92:	4620      	mov	r0, r4
20023c94:	f7fe fe3d 	bl	20022912 <HAL_MPI_CFG_DTR>
20023c98:	e79f      	b.n	20023bda <HAL_FLASH_Init+0x286>
20023c9a:	f884 302e 	strb.w	r3, [r4, #46]	@ 0x2e
20023c9e:	e79c      	b.n	20023bda <HAL_FLASH_Init+0x286>
20023ca0:	2101      	movs	r1, #1
20023ca2:	4620      	mov	r0, r4
20023ca4:	f7fe fcc2 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20023ca8:	68e3      	ldr	r3, [r4, #12]
20023caa:	2102      	movs	r1, #2
20023cac:	791a      	ldrb	r2, [r3, #4]
20023cae:	4620      	mov	r0, r4
20023cb0:	f7fe ff01 	bl	20022ab6 <HAL_FLASH_ISSUE_CMD>
20023cb4:	4620      	mov	r0, r4
20023cb6:	f7fe fd0f 	bl	200226d8 <HAL_FLASH_READ32>
20023cba:	4605      	mov	r5, r0
20023cbc:	200a      	movs	r0, #10
20023cbe:	f7fd fee4 	bl	20021a8a <HAL_Delay_us>
20023cc2:	07eb      	lsls	r3, r5, #31
20023cc4:	d4ec      	bmi.n	20023ca0 <HAL_FLASH_Init+0x34c>
20023cc6:	4631      	mov	r1, r6
20023cc8:	4620      	mov	r0, r4
20023cca:	f7ff fb9e 	bl	2002340a <nand_clear_status>
20023cce:	f894 3028 	ldrb.w	r3, [r4, #40]	@ 0x28
20023cd2:	2b02      	cmp	r3, #2
20023cd4:	d181      	bne.n	20023bda <HAL_FLASH_Init+0x286>
20023cd6:	2101      	movs	r1, #1
20023cd8:	4620      	mov	r0, r4
20023cda:	f7ff fb65 	bl	200233a8 <HAL_NAND_EN_QUAL>
20023cde:	e77c      	b.n	20023bda <HAL_FLASH_Init+0x286>
20023ce0:	03938700 	.word	0x03938700

20023ce4 <HAL_MPI_OPSRAM_CAL_DELAY>:
20023ce4:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
20023ce8:	4b21      	ldr	r3, [pc, #132]	@ (20023d70 <HAL_MPI_OPSRAM_CAL_DELAY+0x8c>)
20023cea:	4616      	mov	r6, r2
20023cec:	6982      	ldr	r2, [r0, #24]
20023cee:	4605      	mov	r5, r0
20023cf0:	429a      	cmp	r2, r3
20023cf2:	460f      	mov	r7, r1
20023cf4:	d805      	bhi.n	20023d02 <HAL_MPI_OPSRAM_CAL_DELAY+0x1e>
20023cf6:	231f      	movs	r3, #31
20023cf8:	2000      	movs	r0, #0
20023cfa:	700b      	strb	r3, [r1, #0]
20023cfc:	7033      	strb	r3, [r6, #0]
20023cfe:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
20023d02:	f04f 4200 	mov.w	r2, #2147483648	@ 0x80000000
20023d06:	6803      	ldr	r3, [r0, #0]
20023d08:	2000      	movs	r0, #0
20023d0a:	65da      	str	r2, [r3, #92]	@ 0x5c
20023d0c:	f7fd febd 	bl	20021a8a <HAL_Delay_us>
20023d10:	2400      	movs	r4, #0
20023d12:	682b      	ldr	r3, [r5, #0]
20023d14:	0222      	lsls	r2, r4, #8
20023d16:	659a      	str	r2, [r3, #88]	@ 0x58
20023d18:	200a      	movs	r0, #10
20023d1a:	f7fd feb6 	bl	20021a8a <HAL_Delay_us>
20023d1e:	682b      	ldr	r3, [r5, #0]
20023d20:	46a0      	mov	r8, r4
20023d22:	6e1b      	ldr	r3, [r3, #96]	@ 0x60
20023d24:	3401      	adds	r4, #1
20023d26:	03da      	lsls	r2, r3, #15
20023d28:	d502      	bpl.n	20023d30 <HAL_MPI_OPSRAM_CAL_DELAY+0x4c>
20023d2a:	2c80      	cmp	r4, #128	@ 0x80
20023d2c:	d1f1      	bne.n	20023d12 <HAL_MPI_OPSRAM_CAL_DELAY+0x2e>
20023d2e:	46a0      	mov	r8, r4
20023d30:	f108 0401 	add.w	r4, r8, #1
20023d34:	2c7f      	cmp	r4, #127	@ 0x7f
20023d36:	d905      	bls.n	20023d44 <HAL_MPI_OPSRAM_CAL_DELAY+0x60>
20023d38:	2001      	movs	r0, #1
20023d3a:	f04f 4280 	mov.w	r2, #1073741824	@ 0x40000000
20023d3e:	682b      	ldr	r3, [r5, #0]
20023d40:	65da      	str	r2, [r3, #92]	@ 0x5c
20023d42:	e7dc      	b.n	20023cfe <HAL_MPI_OPSRAM_CAL_DELAY+0x1a>
20023d44:	682b      	ldr	r3, [r5, #0]
20023d46:	0222      	lsls	r2, r4, #8
20023d48:	659a      	str	r2, [r3, #88]	@ 0x58
20023d4a:	200a      	movs	r0, #10
20023d4c:	f7fd fe9d 	bl	20021a8a <HAL_Delay_us>
20023d50:	682b      	ldr	r3, [r5, #0]
20023d52:	6e1b      	ldr	r3, [r3, #96]	@ 0x60
20023d54:	03db      	lsls	r3, r3, #15
20023d56:	d401      	bmi.n	20023d5c <HAL_MPI_OPSRAM_CAL_DELAY+0x78>
20023d58:	3401      	adds	r4, #1
20023d5a:	e7eb      	b.n	20023d34 <HAL_MPI_OPSRAM_CAL_DELAY+0x50>
20023d5c:	eba4 0408 	sub.w	r4, r4, r8
20023d60:	f3c4 0447 	ubfx	r4, r4, #1, #8
20023d64:	1f63      	subs	r3, r4, #5
20023d66:	703b      	strb	r3, [r7, #0]
20023d68:	2000      	movs	r0, #0
20023d6a:	7034      	strb	r4, [r6, #0]
20023d6c:	e7e5      	b.n	20023d3a <HAL_MPI_OPSRAM_CAL_DELAY+0x56>
20023d6e:	bf00      	nop
20023d70:	016e3600 	.word	0x016e3600

20023d74 <HAL_SPI_PSRAM_Init>:
20023d74:	b537      	push	{r0, r1, r2, r4, r5, lr}
20023d76:	4614      	mov	r4, r2
20023d78:	4605      	mov	r5, r0
20023d7a:	2800      	cmp	r0, #0
20023d7c:	d043      	beq.n	20023e06 <HAL_SPI_PSRAM_Init+0x92>
20023d7e:	2900      	cmp	r1, #0
20023d80:	d041      	beq.n	20023e06 <HAL_SPI_PSRAM_Init+0x92>
20023d82:	f7fe fbd9 	bl	20022538 <HAL_QSPI_Init>
20023d86:	4628      	mov	r0, r5
20023d88:	b2e1      	uxtb	r1, r4
20023d8a:	f7fe fcb0 	bl	200226ee <HAL_FLASH_SET_CLK_rom>
20023d8e:	4628      	mov	r0, r5
20023d90:	f7ff fd7e 	bl	20023890 <HAL_QSPI_GET_CLK>
20023d94:	4b1d      	ldr	r3, [pc, #116]	@ (20023e0c <HAL_SPI_PSRAM_Init+0x98>)
20023d96:	4298      	cmp	r0, r3
20023d98:	d930      	bls.n	20023dfc <HAL_SPI_PSRAM_Init+0x88>
20023d9a:	4b1d      	ldr	r3, [pc, #116]	@ (20023e10 <HAL_SPI_PSRAM_Init+0x9c>)
20023d9c:	4298      	cmp	r0, r3
20023d9e:	d92f      	bls.n	20023e00 <HAL_SPI_PSRAM_Init+0x8c>
20023da0:	4b1c      	ldr	r3, [pc, #112]	@ (20023e14 <HAL_SPI_PSRAM_Init+0xa0>)
20023da2:	4298      	cmp	r0, r3
20023da4:	d922      	bls.n	20023dec <HAL_SPI_PSRAM_Init+0x78>
20023da6:	f240 34b6 	movw	r4, #950	@ 0x3b6
20023daa:	f240 4374 	movw	r3, #1140	@ 0x474
20023dae:	4a1a      	ldr	r2, [pc, #104]	@ (20023e18 <HAL_SPI_PSRAM_Init+0xa4>)
20023db0:	4290      	cmp	r0, r2
20023db2:	bf88      	it	hi
20023db4:	461c      	movhi	r4, r3
20023db6:	2200      	movs	r2, #0
20023db8:	2101      	movs	r1, #1
20023dba:	4628      	mov	r0, r5
20023dbc:	f7ff f8e6 	bl	20022f8c <HAL_QSPI_SET_CLK_INV>
20023dc0:	2100      	movs	r1, #0
20023dc2:	4622      	mov	r2, r4
20023dc4:	2302      	movs	r3, #2
20023dc6:	4628      	mov	r0, r5
20023dc8:	9100      	str	r1, [sp, #0]
20023dca:	f7fe fd3b 	bl	20022844 <HAL_FLASH_SET_CS_TIME>
20023dce:	4604      	mov	r4, r0
20023dd0:	b948      	cbnz	r0, 20023de6 <HAL_SPI_PSRAM_Init+0x72>
20023dd2:	2106      	movs	r1, #6
20023dd4:	4628      	mov	r0, r5
20023dd6:	f7fe fd4a 	bl	2002286e <HAL_FLASH_SET_ROW_BOUNDARY>
20023dda:	4604      	mov	r4, r0
20023ddc:	b918      	cbnz	r0, 20023de6 <HAL_SPI_PSRAM_Init+0x72>
20023dde:	2101      	movs	r1, #1
20023de0:	4628      	mov	r0, r5
20023de2:	f7fe fcea 	bl	200227ba <HAL_FLASH_ENABLE_QSPI>
20023de6:	4620      	mov	r0, r4
20023de8:	b003      	add	sp, #12
20023dea:	bd30      	pop	{r4, r5, pc}
20023dec:	4b0b      	ldr	r3, [pc, #44]	@ (20023e1c <HAL_SPI_PSRAM_Init+0xa8>)
20023dee:	f44f 743e 	mov.w	r4, #760	@ 0x2f8
20023df2:	4298      	cmp	r0, r3
20023df4:	d8df      	bhi.n	20023db6 <HAL_SPI_PSRAM_Init+0x42>
20023df6:	2200      	movs	r2, #0
20023df8:	4611      	mov	r1, r2
20023dfa:	e7de      	b.n	20023dba <HAL_SPI_PSRAM_Init+0x46>
20023dfc:	24b4      	movs	r4, #180	@ 0xb4
20023dfe:	e7fa      	b.n	20023df6 <HAL_SPI_PSRAM_Init+0x82>
20023e00:	f44f 74be 	mov.w	r4, #380	@ 0x17c
20023e04:	e7f7      	b.n	20023df6 <HAL_SPI_PSRAM_Init+0x82>
20023e06:	2401      	movs	r4, #1
20023e08:	e7ed      	b.n	20023de6 <HAL_SPI_PSRAM_Init+0x72>
20023e0a:	bf00      	nop
20023e0c:	016e3600 	.word	0x016e3600
20023e10:	02dc6c00 	.word	0x02dc6c00
20023e14:	05b8d800 	.word	0x05b8d800
20023e18:	07270e00 	.word	0x07270e00
20023e1c:	03938700 	.word	0x03938700

20023e20 <HAL_MPI_MR_WRITE>:
20023e20:	b5f0      	push	{r4, r5, r6, r7, lr}
20023e22:	460e      	mov	r6, r1
20023e24:	4617      	mov	r7, r2
20023e26:	4605      	mov	r5, r0
20023e28:	b087      	sub	sp, #28
20023e2a:	b1d8      	cbz	r0, 20023e64 <HAL_MPI_MR_WRITE+0x44>
20023e2c:	2207      	movs	r2, #7
20023e2e:	2400      	movs	r4, #0
20023e30:	2303      	movs	r3, #3
20023e32:	e9cd 2203 	strd	r2, r2, [sp, #12]
20023e36:	2101      	movs	r1, #1
20023e38:	e9cd 4301 	strd	r4, r3, [sp, #4]
20023e3c:	9400      	str	r4, [sp, #0]
20023e3e:	4623      	mov	r3, r4
20023e40:	f7fe fc5e 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20023e44:	2102      	movs	r1, #2
20023e46:	4628      	mov	r0, r5
20023e48:	f7fe fbf0 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20023e4c:	4639      	mov	r1, r7
20023e4e:	4628      	mov	r0, r5
20023e50:	f7fe fbe5 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20023e54:	4632      	mov	r2, r6
20023e56:	21c0      	movs	r1, #192	@ 0xc0
20023e58:	4628      	mov	r0, r5
20023e5a:	f7fe fc0c 	bl	20022676 <HAL_FLASH_SET_CMD>
20023e5e:	4620      	mov	r0, r4
20023e60:	b007      	add	sp, #28
20023e62:	bdf0      	pop	{r4, r5, r6, r7, pc}
20023e64:	2001      	movs	r0, #1
20023e66:	e7fb      	b.n	20023e60 <HAL_MPI_MR_WRITE+0x40>

20023e68 <HAL_MPI_SET_FIXLAT>:
20023e68:	e92d 41ff 	stmdb	sp!, {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
20023e6c:	460c      	mov	r4, r1
20023e6e:	4616      	mov	r6, r2
20023e70:	461f      	mov	r7, r3
20023e72:	4605      	mov	r5, r0
20023e74:	2800      	cmp	r0, #0
20023e76:	d040      	beq.n	20023efa <HAL_MPI_SET_FIXLAT+0x92>
20023e78:	466b      	mov	r3, sp
20023e7a:	4a21      	ldr	r2, [pc, #132]	@ (20023f00 <HAL_MPI_SET_FIXLAT+0x98>)
20023e7c:	6810      	ldr	r0, [r2, #0]
20023e7e:	6851      	ldr	r1, [r2, #4]
20023e80:	c303      	stmia	r3!, {r0, r1}
20023e82:	6890      	ldr	r0, [r2, #8]
20023e84:	68d1      	ldr	r1, [r2, #12]
20023e86:	c303      	stmia	r3!, {r0, r1}
20023e88:	4628      	mov	r0, r5
20023e8a:	b2e1      	uxtb	r1, r4
20023e8c:	f7fe fd22 	bl	200228d4 <HAL_MPI_EN_FIXLAT>
20023e90:	f107 0310 	add.w	r3, r7, #16
20023e94:	446b      	add	r3, sp
20023e96:	f813 8c08 	ldrb.w	r8, [r3, #-8]
20023e9a:	ea4f 1848 	mov.w	r8, r8, lsl #5
20023e9e:	fa5f f888 	uxtb.w	r8, r8
20023ea2:	b30c      	cbz	r4, 20023ee8 <HAL_MPI_SET_FIXLAT+0x80>
20023ea4:	ab04      	add	r3, sp, #16
20023ea6:	eb03 0356 	add.w	r3, r3, r6, lsr #1
20023eaa:	f813 4c10 	ldrb.w	r4, [r3, #-16]
20023eae:	00a4      	lsls	r4, r4, #2
20023eb0:	f044 0421 	orr.w	r4, r4, #33	@ 0x21
20023eb4:	b264      	sxtb	r4, r4
20023eb6:	f004 02fd 	and.w	r2, r4, #253	@ 0xfd
20023eba:	2100      	movs	r1, #0
20023ebc:	4628      	mov	r0, r5
20023ebe:	f7ff ffaf 	bl	20023e20 <HAL_MPI_MR_WRITE>
20023ec2:	1e71      	subs	r1, r6, #1
20023ec4:	4628      	mov	r0, r5
20023ec6:	b249      	sxtb	r1, r1
20023ec8:	f7fe fd2e 	bl	20022928 <HAL_MPI_MODIFY_RCMD_DELAY>
20023ecc:	4642      	mov	r2, r8
20023ece:	2104      	movs	r1, #4
20023ed0:	4628      	mov	r0, r5
20023ed2:	f7ff ffa5 	bl	20023e20 <HAL_MPI_MR_WRITE>
20023ed6:	1e79      	subs	r1, r7, #1
20023ed8:	4628      	mov	r0, r5
20023eda:	b249      	sxtb	r1, r1
20023edc:	f7fe fd2d 	bl	2002293a <HAL_MPI_MODIFY_WCMD_DELAY>
20023ee0:	2000      	movs	r0, #0
20023ee2:	b004      	add	sp, #16
20023ee4:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
20023ee8:	f106 0310 	add.w	r3, r6, #16
20023eec:	446b      	add	r3, sp
20023eee:	f813 4c10 	ldrb.w	r4, [r3, #-16]
20023ef2:	00a4      	lsls	r4, r4, #2
20023ef4:	f044 0401 	orr.w	r4, r4, #1
20023ef8:	e7dc      	b.n	20023eb4 <HAL_MPI_SET_FIXLAT+0x4c>
20023efa:	2001      	movs	r0, #1
20023efc:	e7f1      	b.n	20023ee2 <HAL_MPI_SET_FIXLAT+0x7a>
20023efe:	bf00      	nop
20023f00:	20027818 	.word	0x20027818

20023f04 <HAL_LEGACY_MR_WRITE>:
20023f04:	b5f0      	push	{r4, r5, r6, r7, lr}
20023f06:	460e      	mov	r6, r1
20023f08:	4617      	mov	r7, r2
20023f0a:	4604      	mov	r4, r0
20023f0c:	b087      	sub	sp, #28
20023f0e:	b1e0      	cbz	r0, 20023f4a <HAL_LEGACY_MR_WRITE+0x46>
20023f10:	2207      	movs	r2, #7
20023f12:	2500      	movs	r5, #0
20023f14:	2302      	movs	r3, #2
20023f16:	e9cd 2203 	strd	r2, r2, [sp, #12]
20023f1a:	e9cd 5301 	strd	r5, r3, [sp, #4]
20023f1e:	9500      	str	r5, [sp, #0]
20023f20:	f990 302e 	ldrsb.w	r3, [r0, #46]	@ 0x2e
20023f24:	2101      	movs	r1, #1
20023f26:	f7fe fbeb 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20023f2a:	2104      	movs	r1, #4
20023f2c:	4620      	mov	r0, r4
20023f2e:	f7fe fb7d 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
20023f32:	4639      	mov	r1, r7
20023f34:	4620      	mov	r0, r4
20023f36:	f7fe fb72 	bl	2002261e <HAL_FLASH_WRITE_WORD>
20023f3a:	4632      	mov	r2, r6
20023f3c:	21c0      	movs	r1, #192	@ 0xc0
20023f3e:	4620      	mov	r0, r4
20023f40:	f7fe fb99 	bl	20022676 <HAL_FLASH_SET_CMD>
20023f44:	4628      	mov	r0, r5
20023f46:	b007      	add	sp, #28
20023f48:	bdf0      	pop	{r4, r5, r6, r7, pc}
20023f4a:	2001      	movs	r0, #1
20023f4c:	e7fb      	b.n	20023f46 <HAL_LEGACY_MR_WRITE+0x42>

20023f4e <HAL_LEGACY_CFG_READ>:
20023f4e:	b530      	push	{r4, r5, lr}
20023f50:	4605      	mov	r5, r0
20023f52:	b085      	sub	sp, #20
20023f54:	b1a0      	cbz	r0, 20023f80 <HAL_LEGACY_CFG_READ+0x32>
20023f56:	2400      	movs	r4, #0
20023f58:	2107      	movs	r1, #7
20023f5a:	2302      	movs	r3, #2
20023f5c:	f890 202d 	ldrb.w	r2, [r0, #45]	@ 0x2d
20023f60:	e9cd 1102 	strd	r1, r1, [sp, #8]
20023f64:	0052      	lsls	r2, r2, #1
20023f66:	e9cd 4300 	strd	r4, r3, [sp]
20023f6a:	b252      	sxtb	r2, r2
20023f6c:	4623      	mov	r3, r4
20023f6e:	f7fe fb10 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
20023f72:	4621      	mov	r1, r4
20023f74:	4628      	mov	r0, r5
20023f76:	f7fe fb01 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
20023f7a:	4620      	mov	r0, r4
20023f7c:	b005      	add	sp, #20
20023f7e:	bd30      	pop	{r4, r5, pc}
20023f80:	2001      	movs	r0, #1
20023f82:	e7fb      	b.n	20023f7c <HAL_LEGACY_CFG_READ+0x2e>

20023f84 <HAL_LEGACY_CFG_WRITE>:
20023f84:	b530      	push	{r4, r5, lr}
20023f86:	4605      	mov	r5, r0
20023f88:	b085      	sub	sp, #20
20023f8a:	b190      	cbz	r0, 20023fb2 <HAL_LEGACY_CFG_WRITE+0x2e>
20023f8c:	2107      	movs	r1, #7
20023f8e:	2400      	movs	r4, #0
20023f90:	2302      	movs	r3, #2
20023f92:	e9cd 1102 	strd	r1, r1, [sp, #8]
20023f96:	e9cd 4300 	strd	r4, r3, [sp]
20023f9a:	4623      	mov	r3, r4
20023f9c:	f990 202e 	ldrsb.w	r2, [r0, #46]	@ 0x2e
20023fa0:	f7fe fb20 	bl	200225e4 <HAL_FLASH_CFG_AHB_WCMD>
20023fa4:	2180      	movs	r1, #128	@ 0x80
20023fa6:	4628      	mov	r0, r5
20023fa8:	f7fe fb10 	bl	200225cc <HAL_FLASH_SET_AHB_WCMD>
20023fac:	4620      	mov	r0, r4
20023fae:	b005      	add	sp, #20
20023fb0:	bd30      	pop	{r4, r5, pc}
20023fb2:	2001      	movs	r0, #1
20023fb4:	e7fb      	b.n	20023fae <HAL_LEGACY_CFG_WRITE+0x2a>

20023fb6 <HAL_PSRAM_RESET>:
20023fb6:	b5f0      	push	{r4, r5, r6, r7, lr}
20023fb8:	4604      	mov	r4, r0
20023fba:	b087      	sub	sp, #28
20023fbc:	2800      	cmp	r0, #0
20023fbe:	d03b      	beq.n	20024038 <HAL_PSRAM_RESET+0x82>
20023fc0:	f890 302b 	ldrb.w	r3, [r0, #43]	@ 0x2b
20023fc4:	2b05      	cmp	r3, #5
20023fc6:	d034      	beq.n	20024032 <HAL_PSRAM_RESET+0x7c>
20023fc8:	3b03      	subs	r3, #3
20023fca:	2b01      	cmp	r3, #1
20023fcc:	d82e      	bhi.n	2002402c <HAL_PSRAM_RESET+0x76>
20023fce:	2601      	movs	r6, #1
20023fd0:	2703      	movs	r7, #3
20023fd2:	2300      	movs	r3, #0
20023fd4:	2507      	movs	r5, #7
20023fd6:	b276      	sxtb	r6, r6
20023fd8:	b27f      	sxtb	r7, r7
20023fda:	461a      	mov	r2, r3
20023fdc:	2101      	movs	r1, #1
20023fde:	4620      	mov	r0, r4
20023fe0:	e9cd 5503 	strd	r5, r5, [sp, #12]
20023fe4:	e9cd 5701 	strd	r5, r7, [sp, #4]
20023fe8:	9600      	str	r6, [sp, #0]
20023fea:	f7fe fb89 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20023fee:	2200      	movs	r2, #0
20023ff0:	21ff      	movs	r1, #255	@ 0xff
20023ff2:	4620      	mov	r0, r4
20023ff4:	f7fe fb3f 	bl	20022676 <HAL_FLASH_SET_CMD>
20023ff8:	f894 302b 	ldrb.w	r3, [r4, #43]	@ 0x2b
20023ffc:	2b05      	cmp	r3, #5
20023ffe:	d10f      	bne.n	20024020 <HAL_PSRAM_RESET+0x6a>
20024000:	2300      	movs	r3, #0
20024002:	2101      	movs	r1, #1
20024004:	461a      	mov	r2, r3
20024006:	4620      	mov	r0, r4
20024008:	e9cd 5503 	strd	r5, r5, [sp, #12]
2002400c:	e9cd 5701 	strd	r5, r7, [sp, #4]
20024010:	9600      	str	r6, [sp, #0]
20024012:	f7fe fb75 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
20024016:	2200      	movs	r2, #0
20024018:	21ff      	movs	r1, #255	@ 0xff
2002401a:	4620      	mov	r0, r4
2002401c:	f7fe fb2b 	bl	20022676 <HAL_FLASH_SET_CMD>
20024020:	2000      	movs	r0, #0
20024022:	f7fd fd32 	bl	20021a8a <HAL_Delay_us>
20024026:	2003      	movs	r0, #3
20024028:	f7fd fd2f 	bl	20021a8a <HAL_Delay_us>
2002402c:	2000      	movs	r0, #0
2002402e:	b007      	add	sp, #28
20024030:	bdf0      	pop	{r4, r5, r6, r7, pc}
20024032:	2603      	movs	r6, #3
20024034:	2702      	movs	r7, #2
20024036:	e7cc      	b.n	20023fd2 <HAL_PSRAM_RESET+0x1c>
20024038:	2001      	movs	r0, #1
2002403a:	e7f8      	b.n	2002402e <HAL_PSRAM_RESET+0x78>

2002403c <HAL_OPI_PSRAM_Init>:
2002403c:	b530      	push	{r4, r5, lr}
2002403e:	4604      	mov	r4, r0
20024040:	b085      	sub	sp, #20
20024042:	2800      	cmp	r0, #0
20024044:	d076      	beq.n	20024134 <HAL_OPI_PSRAM_Init+0xf8>
20024046:	2900      	cmp	r1, #0
20024048:	d074      	beq.n	20024134 <HAL_OPI_PSRAM_Init+0xf8>
2002404a:	f7fe fa75 	bl	20022538 <HAL_QSPI_Init>
2002404e:	6823      	ldr	r3, [r4, #0]
20024050:	2101      	movs	r1, #1
20024052:	4620      	mov	r0, r4
20024054:	681d      	ldr	r5, [r3, #0]
20024056:	f7fe fbbe 	bl	200227d6 <HAL_FLASH_ENABLE_OPI>
2002405a:	2101      	movs	r1, #1
2002405c:	4620      	mov	r0, r4
2002405e:	f7fe fb46 	bl	200226ee <HAL_FLASH_SET_CLK_rom>
20024062:	4620      	mov	r0, r4
20024064:	f7ff fc14 	bl	20023890 <HAL_QSPI_GET_CLK>
20024068:	0840      	lsrs	r0, r0, #1
2002406a:	61a0      	str	r0, [r4, #24]
2002406c:	f10d 020e 	add.w	r2, sp, #14
20024070:	4620      	mov	r0, r4
20024072:	f10d 010f 	add.w	r1, sp, #15
20024076:	f7ff fe35 	bl	20023ce4 <HAL_MPI_OPSRAM_CAL_DELAY>
2002407a:	4603      	mov	r3, r0
2002407c:	b100      	cbz	r0, 20024080 <HAL_OPI_PSRAM_Init+0x44>
2002407e:	e7fe      	b.n	2002407e <HAL_OPI_PSRAM_Init+0x42>
20024080:	69a2      	ldr	r2, [r4, #24]
20024082:	492d      	ldr	r1, [pc, #180]	@ (20024138 <HAL_OPI_PSRAM_Init+0xfc>)
20024084:	428a      	cmp	r2, r1
20024086:	d93b      	bls.n	20024100 <HAL_OPI_PSRAM_Init+0xc4>
20024088:	4b2c      	ldr	r3, [pc, #176]	@ (2002413c <HAL_OPI_PSRAM_Init+0x100>)
2002408a:	429a      	cmp	r2, r3
2002408c:	d93c      	bls.n	20024108 <HAL_OPI_PSRAM_Init+0xcc>
2002408e:	440b      	add	r3, r1
20024090:	429a      	cmp	r2, r3
20024092:	d93f      	bls.n	20024114 <HAL_OPI_PSRAM_Init+0xd8>
20024094:	f503 0337 	add.w	r3, r3, #11993088	@ 0xb70000
20024098:	f503 53d8 	add.w	r3, r3, #6912	@ 0x1b00
2002409c:	429a      	cmp	r2, r3
2002409e:	d93f      	bls.n	20024120 <HAL_OPI_PSRAM_Init+0xe4>
200240a0:	2107      	movs	r1, #7
200240a2:	2014      	movs	r0, #20
200240a4:	2308      	movs	r3, #8
200240a6:	f240 5232 	movw	r2, #1330	@ 0x532
200240aa:	f884 102d 	strb.w	r1, [r4, #45]	@ 0x2d
200240ae:	f884 102e 	strb.w	r1, [r4, #46]	@ 0x2e
200240b2:	2106      	movs	r1, #6
200240b4:	9000      	str	r0, [sp, #0]
200240b6:	4620      	mov	r0, r4
200240b8:	f7fe fbc4 	bl	20022844 <HAL_FLASH_SET_CS_TIME>
200240bc:	2107      	movs	r1, #7
200240be:	4620      	mov	r0, r4
200240c0:	f7fe fbd5 	bl	2002286e <HAL_FLASH_SET_ROW_BOUNDARY>
200240c4:	2101      	movs	r1, #1
200240c6:	4620      	mov	r0, r4
200240c8:	f7fe fc06 	bl	200228d8 <HAL_MPI_ENABLE_DQS>
200240cc:	f89d 100e 	ldrb.w	r1, [sp, #14]
200240d0:	4620      	mov	r0, r4
200240d2:	f7fe fc05 	bl	200228e0 <HAL_MPI_SET_DQS_DELAY>
200240d6:	2200      	movs	r2, #0
200240d8:	f89d 100f 	ldrb.w	r1, [sp, #15]
200240dc:	4620      	mov	r0, r4
200240de:	f7fe fc0a 	bl	200228f6 <HAL_MPI_SET_SCK>
200240e2:	2101      	movs	r1, #1
200240e4:	4620      	mov	r0, r4
200240e6:	f7fe fb68 	bl	200227ba <HAL_FLASH_ENABLE_QSPI>
200240ea:	07eb      	lsls	r3, r5, #31
200240ec:	d405      	bmi.n	200240fa <HAL_OPI_PSRAM_Init+0xbe>
200240ee:	4b14      	ldr	r3, [pc, #80]	@ (20024140 <HAL_OPI_PSRAM_Init+0x104>)
200240f0:	681b      	ldr	r3, [r3, #0]
200240f2:	f003 0303 	and.w	r3, r3, #3
200240f6:	2b03      	cmp	r3, #3
200240f8:	d118      	bne.n	2002412c <HAL_OPI_PSRAM_Init+0xf0>
200240fa:	2000      	movs	r0, #0
200240fc:	b005      	add	sp, #20
200240fe:	bd30      	pop	{r4, r5, pc}
20024100:	2103      	movs	r1, #3
20024102:	22b4      	movs	r2, #180	@ 0xb4
20024104:	4608      	mov	r0, r1
20024106:	e7d0      	b.n	200240aa <HAL_OPI_PSRAM_Init+0x6e>
20024108:	2105      	movs	r1, #5
2002410a:	200e      	movs	r0, #14
2002410c:	2303      	movs	r3, #3
2002410e:	f240 32b6 	movw	r2, #950	@ 0x3b6
20024112:	e7ca      	b.n	200240aa <HAL_OPI_PSRAM_Init+0x6e>
20024114:	2106      	movs	r1, #6
20024116:	2011      	movs	r0, #17
20024118:	2305      	movs	r3, #5
2002411a:	f240 4274 	movw	r2, #1140	@ 0x474
2002411e:	e7c4      	b.n	200240aa <HAL_OPI_PSRAM_Init+0x6e>
20024120:	2106      	movs	r1, #6
20024122:	2013      	movs	r0, #19
20024124:	460b      	mov	r3, r1
20024126:	f240 42d3 	movw	r2, #1235	@ 0x4d3
2002412a:	e7be      	b.n	200240aa <HAL_OPI_PSRAM_Init+0x6e>
2002412c:	4620      	mov	r0, r4
2002412e:	f7ff ff42 	bl	20023fb6 <HAL_PSRAM_RESET>
20024132:	e7e2      	b.n	200240fa <HAL_OPI_PSRAM_Init+0xbe>
20024134:	2001      	movs	r0, #1
20024136:	e7e1      	b.n	200240fc <HAL_OPI_PSRAM_Init+0xc0>
20024138:	016e3600 	.word	0x016e3600
2002413c:	07270e00 	.word	0x07270e00
20024140:	500c0000 	.word	0x500c0000

20024144 <HAL_LEGACY_PSRAM_Init>:
20024144:	b5f0      	push	{r4, r5, r6, r7, lr}
20024146:	4604      	mov	r4, r0
20024148:	b085      	sub	sp, #20
2002414a:	2800      	cmp	r0, #0
2002414c:	f000 809e 	beq.w	2002428c <HAL_LEGACY_PSRAM_Init+0x148>
20024150:	2900      	cmp	r1, #0
20024152:	f000 809b 	beq.w	2002428c <HAL_LEGACY_PSRAM_Init+0x148>
20024156:	f7fe f9ef 	bl	20022538 <HAL_QSPI_Init>
2002415a:	6823      	ldr	r3, [r4, #0]
2002415c:	2101      	movs	r1, #1
2002415e:	4620      	mov	r0, r4
20024160:	681e      	ldr	r6, [r3, #0]
20024162:	f7fe fb38 	bl	200227d6 <HAL_FLASH_ENABLE_OPI>
20024166:	2101      	movs	r1, #1
20024168:	4620      	mov	r0, r4
2002416a:	f7fe fac0 	bl	200226ee <HAL_FLASH_SET_CLK_rom>
2002416e:	4620      	mov	r0, r4
20024170:	f7ff fb8e 	bl	20023890 <HAL_QSPI_GET_CLK>
20024174:	0845      	lsrs	r5, r0, #1
20024176:	61a5      	str	r5, [r4, #24]
20024178:	4620      	mov	r0, r4
2002417a:	f10d 020e 	add.w	r2, sp, #14
2002417e:	f10d 010f 	add.w	r1, sp, #15
20024182:	f7ff fdaf 	bl	20023ce4 <HAL_MPI_OPSRAM_CAL_DELAY>
20024186:	4603      	mov	r3, r0
20024188:	b100      	cbz	r0, 2002418c <HAL_LEGACY_PSRAM_Init+0x48>
2002418a:	e7fe      	b.n	2002418a <HAL_LEGACY_PSRAM_Init+0x46>
2002418c:	4a40      	ldr	r2, [pc, #256]	@ (20024290 <HAL_LEGACY_PSRAM_Init+0x14c>)
2002418e:	4f41      	ldr	r7, [pc, #260]	@ (20024294 <HAL_LEGACY_PSRAM_Init+0x150>)
20024190:	4295      	cmp	r5, r2
20024192:	d95a      	bls.n	2002424a <HAL_LEGACY_PSRAM_Init+0x106>
20024194:	42bd      	cmp	r5, r7
20024196:	d95b      	bls.n	20024250 <HAL_LEGACY_PSRAM_Init+0x10c>
20024198:	4b3f      	ldr	r3, [pc, #252]	@ (20024298 <HAL_LEGACY_PSRAM_Init+0x154>)
2002419a:	429d      	cmp	r5, r3
2002419c:	d95d      	bls.n	2002425a <HAL_LEGACY_PSRAM_Init+0x116>
2002419e:	f503 0337 	add.w	r3, r3, #11993088	@ 0xb70000
200241a2:	f503 53d8 	add.w	r3, r3, #6912	@ 0x1b00
200241a6:	429d      	cmp	r5, r3
200241a8:	d95c      	bls.n	20024264 <HAL_LEGACY_PSRAM_Init+0x120>
200241aa:	f503 0337 	add.w	r3, r3, #11993088	@ 0xb70000
200241ae:	f503 53d8 	add.w	r3, r3, #6912	@ 0x1b00
200241b2:	429d      	cmp	r5, r3
200241b4:	d85b      	bhi.n	2002426e <HAL_LEGACY_PSRAM_Init+0x12a>
200241b6:	2114      	movs	r1, #20
200241b8:	2308      	movs	r3, #8
200241ba:	f240 5232 	movw	r2, #1330	@ 0x532
200241be:	9100      	str	r1, [sp, #0]
200241c0:	4620      	mov	r0, r4
200241c2:	2106      	movs	r1, #6
200241c4:	f7fe fb3e 	bl	20022844 <HAL_FLASH_SET_CS_TIME>
200241c8:	2107      	movs	r1, #7
200241ca:	4620      	mov	r0, r4
200241cc:	f7fe fb4f 	bl	2002286e <HAL_FLASH_SET_ROW_BOUNDARY>
200241d0:	2101      	movs	r1, #1
200241d2:	4620      	mov	r0, r4
200241d4:	f7fe fb80 	bl	200228d8 <HAL_MPI_ENABLE_DQS>
200241d8:	f89d 100e 	ldrb.w	r1, [sp, #14]
200241dc:	4620      	mov	r0, r4
200241de:	f7fe fb7f 	bl	200228e0 <HAL_MPI_SET_DQS_DELAY>
200241e2:	2200      	movs	r2, #0
200241e4:	f89d 100f 	ldrb.w	r1, [sp, #15]
200241e8:	4620      	mov	r0, r4
200241ea:	f7fe fb84 	bl	200228f6 <HAL_MPI_SET_SCK>
200241ee:	2101      	movs	r1, #1
200241f0:	4620      	mov	r0, r4
200241f2:	f7fe fb46 	bl	20022882 <HAL_FLASH_SET_LEGACY>
200241f6:	2101      	movs	r1, #1
200241f8:	4620      	mov	r0, r4
200241fa:	f7fe fade 	bl	200227ba <HAL_FLASH_ENABLE_QSPI>
200241fe:	07f3      	lsls	r3, r6, #31
20024200:	d405      	bmi.n	2002420e <HAL_LEGACY_PSRAM_Init+0xca>
20024202:	f894 302f 	ldrb.w	r3, [r4, #47]	@ 0x2f
20024206:	b913      	cbnz	r3, 2002420e <HAL_LEGACY_PSRAM_Init+0xca>
20024208:	4620      	mov	r0, r4
2002420a:	f7ff fed4 	bl	20023fb6 <HAL_PSRAM_RESET>
2002420e:	42bd      	cmp	r5, r7
20024210:	d932      	bls.n	20024278 <HAL_LEGACY_PSRAM_Init+0x134>
20024212:	4b22      	ldr	r3, [pc, #136]	@ (2002429c <HAL_LEGACY_PSRAM_Init+0x158>)
20024214:	429d      	cmp	r5, r3
20024216:	d934      	bls.n	20024282 <HAL_LEGACY_PSRAM_Init+0x13e>
20024218:	2206      	movs	r2, #6
2002421a:	2302      	movs	r3, #2
2002421c:	2588      	movs	r5, #136	@ 0x88
2002421e:	263b      	movs	r6, #59	@ 0x3b
20024220:	f884 302e 	strb.w	r3, [r4, #46]	@ 0x2e
20024224:	2101      	movs	r1, #1
20024226:	f884 202d 	strb.w	r2, [r4, #45]	@ 0x2d
2002422a:	4620      	mov	r0, r4
2002422c:	f7fe fb52 	bl	200228d4 <HAL_MPI_EN_FIXLAT>
20024230:	4632      	mov	r2, r6
20024232:	2100      	movs	r1, #0
20024234:	4620      	mov	r0, r4
20024236:	f7ff fe65 	bl	20023f04 <HAL_LEGACY_MR_WRITE>
2002423a:	462a      	mov	r2, r5
2002423c:	2104      	movs	r1, #4
2002423e:	4620      	mov	r0, r4
20024240:	f7ff fe60 	bl	20023f04 <HAL_LEGACY_MR_WRITE>
20024244:	2000      	movs	r0, #0
20024246:	b005      	add	sp, #20
20024248:	bdf0      	pop	{r4, r5, r6, r7, pc}
2002424a:	2103      	movs	r1, #3
2002424c:	22b4      	movs	r2, #180	@ 0xb4
2002424e:	e7b6      	b.n	200241be <HAL_LEGACY_PSRAM_Init+0x7a>
20024250:	210e      	movs	r1, #14
20024252:	2303      	movs	r3, #3
20024254:	f240 32b6 	movw	r2, #950	@ 0x3b6
20024258:	e7b1      	b.n	200241be <HAL_LEGACY_PSRAM_Init+0x7a>
2002425a:	2111      	movs	r1, #17
2002425c:	2305      	movs	r3, #5
2002425e:	f240 4274 	movw	r2, #1140	@ 0x474
20024262:	e7ac      	b.n	200241be <HAL_LEGACY_PSRAM_Init+0x7a>
20024264:	2113      	movs	r1, #19
20024266:	2306      	movs	r3, #6
20024268:	f240 42d3 	movw	r2, #1235	@ 0x4d3
2002426c:	e7a7      	b.n	200241be <HAL_LEGACY_PSRAM_Init+0x7a>
2002426e:	2117      	movs	r1, #23
20024270:	2309      	movs	r3, #9
20024272:	f44f 62be 	mov.w	r2, #1520	@ 0x5f0
20024276:	e7a2      	b.n	200241be <HAL_LEGACY_PSRAM_Init+0x7a>
20024278:	2204      	movs	r2, #4
2002427a:	2300      	movs	r3, #0
2002427c:	2508      	movs	r5, #8
2002427e:	2633      	movs	r6, #51	@ 0x33
20024280:	e7ce      	b.n	20024220 <HAL_LEGACY_PSRAM_Init+0xdc>
20024282:	2205      	movs	r2, #5
20024284:	2300      	movs	r3, #0
20024286:	2508      	movs	r5, #8
20024288:	2637      	movs	r6, #55	@ 0x37
2002428a:	e7c9      	b.n	20024220 <HAL_LEGACY_PSRAM_Init+0xdc>
2002428c:	2001      	movs	r0, #1
2002428e:	e7da      	b.n	20024246 <HAL_LEGACY_PSRAM_Init+0x102>
20024290:	016e3600 	.word	0x016e3600
20024294:	07270e00 	.word	0x07270e00
20024298:	08954400 	.word	0x08954400
2002429c:	094c5f00 	.word	0x094c5f00

200242a0 <HAL_HYPER_PSRAM_WriteCR>:
200242a0:	b570      	push	{r4, r5, r6, lr}
200242a2:	460e      	mov	r6, r1
200242a4:	4615      	mov	r5, r2
200242a6:	4604      	mov	r4, r0
200242a8:	b086      	sub	sp, #24
200242aa:	b1f8      	cbz	r0, 200242ec <HAL_HYPER_PSRAM_WriteCR+0x4c>
200242ac:	2207      	movs	r2, #7
200242ae:	2303      	movs	r3, #3
200242b0:	e9cd 2301 	strd	r2, r3, [sp, #4]
200242b4:	2300      	movs	r3, #0
200242b6:	e9cd 2203 	strd	r2, r2, [sp, #12]
200242ba:	9300      	str	r3, [sp, #0]
200242bc:	2101      	movs	r1, #1
200242be:	f7fe fa1f 	bl	20022700 <HAL_FLASH_MANUAL_CMD>
200242c2:	4631      	mov	r1, r6
200242c4:	4620      	mov	r0, r4
200242c6:	f7fe f9c5 	bl	20022654 <HAL_FLASH_WRITE_ABYTE>
200242ca:	2102      	movs	r1, #2
200242cc:	4620      	mov	r0, r4
200242ce:	f7fe f9ad 	bl	2002262c <HAL_FLASH_WRITE_DLEN>
200242d2:	4629      	mov	r1, r5
200242d4:	4620      	mov	r0, r4
200242d6:	f7fe f9a2 	bl	2002261e <HAL_FLASH_WRITE_WORD>
200242da:	f44f 3280 	mov.w	r2, #65536	@ 0x10000
200242de:	2160      	movs	r1, #96	@ 0x60
200242e0:	4620      	mov	r0, r4
200242e2:	b006      	add	sp, #24
200242e4:	e8bd 4070 	ldmia.w	sp!, {r4, r5, r6, lr}
200242e8:	f7fe b9c5 	b.w	20022676 <HAL_FLASH_SET_CMD>
200242ec:	b006      	add	sp, #24
200242ee:	bd70      	pop	{r4, r5, r6, pc}

200242f0 <HAL_HYPER_PSRAM_Init>:
200242f0:	b538      	push	{r3, r4, r5, lr}
200242f2:	4605      	mov	r5, r0
200242f4:	2201      	movs	r2, #1
200242f6:	f7ff fea1 	bl	2002403c <HAL_OPI_PSRAM_Init>
200242fa:	69ac      	ldr	r4, [r5, #24]
200242fc:	4b12      	ldr	r3, [pc, #72]	@ (20024348 <HAL_HYPER_PSRAM_Init+0x58>)
200242fe:	429c      	cmp	r4, r3
20024300:	d91c      	bls.n	2002433c <HAL_HYPER_PSRAM_Init+0x4c>
20024302:	4b12      	ldr	r3, [pc, #72]	@ (2002434c <HAL_HYPER_PSRAM_Init+0x5c>)
20024304:	429c      	cmp	r4, r3
20024306:	d91b      	bls.n	20024340 <HAL_HYPER_PSRAM_Init+0x50>
20024308:	4b11      	ldr	r3, [pc, #68]	@ (20024350 <HAL_HYPER_PSRAM_Init+0x60>)
2002430a:	429c      	cmp	r4, r3
2002430c:	d91a      	bls.n	20024344 <HAL_HYPER_PSRAM_Init+0x54>
2002430e:	4b11      	ldr	r3, [pc, #68]	@ (20024354 <HAL_HYPER_PSRAM_Init+0x64>)
20024310:	429c      	cmp	r4, r3
20024312:	bf8c      	ite	hi
20024314:	2402      	movhi	r4, #2
20024316:	2401      	movls	r4, #1
20024318:	2101      	movs	r1, #1
2002431a:	4628      	mov	r0, r5
2002431c:	f7fe fa69 	bl	200227f2 <HAL_FLASH_ENABLE_HYPER>
20024320:	f240 428f 	movw	r2, #1167	@ 0x48f
20024324:	4628      	mov	r0, r5
20024326:	ea42 3204 	orr.w	r2, r2, r4, lsl #12
2002432a:	2100      	movs	r1, #0
2002432c:	f7ff ffb8 	bl	200242a0 <HAL_HYPER_PSRAM_WriteCR>
20024330:	2101      	movs	r1, #1
20024332:	4628      	mov	r0, r5
20024334:	f7fe face 	bl	200228d4 <HAL_MPI_EN_FIXLAT>
20024338:	2000      	movs	r0, #0
2002433a:	bd38      	pop	{r3, r4, r5, pc}
2002433c:	240e      	movs	r4, #14
2002433e:	e7eb      	b.n	20024318 <HAL_HYPER_PSRAM_Init+0x28>
20024340:	240f      	movs	r4, #15
20024342:	e7e9      	b.n	20024318 <HAL_HYPER_PSRAM_Init+0x28>
20024344:	2400      	movs	r4, #0
20024346:	e7e7      	b.n	20024318 <HAL_HYPER_PSRAM_Init+0x28>
20024348:	0510ff40 	.word	0x0510ff40
2002434c:	0632ea00 	.word	0x0632ea00
20024350:	07ed6b40 	.word	0x07ed6b40
20024354:	09e4f580 	.word	0x09e4f580

20024358 <HAL_HYPER_CFG_READ>:
20024358:	b51f      	push	{r0, r1, r2, r3, r4, lr}
2002435a:	b160      	cbz	r0, 20024376 <HAL_HYPER_CFG_READ+0x1e>
2002435c:	2107      	movs	r1, #7
2002435e:	2303      	movs	r3, #3
20024360:	f890 202d 	ldrb.w	r2, [r0, #45]	@ 0x2d
20024364:	e9cd 1300 	strd	r1, r3, [sp]
20024368:	3a01      	subs	r2, #1
2002436a:	2300      	movs	r3, #0
2002436c:	e9cd 1102 	strd	r1, r1, [sp, #8]
20024370:	b252      	sxtb	r2, r2
20024372:	f7fe f90e 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
20024376:	b005      	add	sp, #20
20024378:	f85d fb04 	ldr.w	pc, [sp], #4

2002437c <HAL_HYPER_CFG_WRITE>:
2002437c:	b51f      	push	{r0, r1, r2, r3, r4, lr}
2002437e:	b160      	cbz	r0, 2002439a <HAL_HYPER_CFG_WRITE+0x1e>
20024380:	2107      	movs	r1, #7
20024382:	2303      	movs	r3, #3
20024384:	f890 202e 	ldrb.w	r2, [r0, #46]	@ 0x2e
20024388:	e9cd 1300 	strd	r1, r3, [sp]
2002438c:	3a01      	subs	r2, #1
2002438e:	2300      	movs	r3, #0
20024390:	e9cd 1102 	strd	r1, r1, [sp, #8]
20024394:	b252      	sxtb	r2, r2
20024396:	f7fe f925 	bl	200225e4 <HAL_FLASH_CFG_AHB_WCMD>
2002439a:	b005      	add	sp, #20
2002439c:	f85d fb04 	ldr.w	pc, [sp], #4

200243a0 <HAL_MPI_PSRAM_Init>:
200243a0:	e92d 47ff 	stmdb	sp!, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, sl, lr}
200243a4:	690b      	ldr	r3, [r1, #16]
200243a6:	4604      	mov	r4, r0
200243a8:	f880 302b 	strb.w	r3, [r0, #43]	@ 0x2b
200243ac:	690b      	ldr	r3, [r1, #16]
200243ae:	3b03      	subs	r3, #3
200243b0:	2b03      	cmp	r3, #3
200243b2:	f200 8085 	bhi.w	200244c0 <HAL_MPI_PSRAM_Init+0x120>
200243b6:	e8df f003 	tbb	[pc, r3]
200243ba:	6302      	.short	0x6302
200243bc:	7958      	.short	0x7958
200243be:	4620      	mov	r0, r4
200243c0:	f7ff fe3c 	bl	2002403c <HAL_OPI_PSRAM_Init>
200243c4:	2203      	movs	r2, #3
200243c6:	4606      	mov	r6, r0
200243c8:	2108      	movs	r1, #8
200243ca:	4620      	mov	r0, r4
200243cc:	f7ff fd28 	bl	20023e20 <HAL_MPI_MR_WRITE>
200243d0:	4620      	mov	r0, r4
200243d2:	f7ff fa5d 	bl	20023890 <HAL_QSPI_GET_CLK>
200243d6:	4b4d      	ldr	r3, [pc, #308]	@ (2002450c <HAL_MPI_PSRAM_Init+0x16c>)
200243d8:	4298      	cmp	r0, r3
200243da:	d95f      	bls.n	2002449c <HAL_MPI_PSRAM_Init+0xfc>
200243dc:	f103 63a4 	add.w	r3, r3, #85983232	@ 0x5200000
200243e0:	f503 4383 	add.w	r3, r3, #16768	@ 0x4180
200243e4:	4298      	cmp	r0, r3
200243e6:	d95b      	bls.n	200244a0 <HAL_MPI_PSRAM_Init+0x100>
200243e8:	f103 7337 	add.w	r3, r3, #47972352	@ 0x2dc0000
200243ec:	f503 43d8 	add.w	r3, r3, #27648	@ 0x6c00
200243f0:	4298      	cmp	r0, r3
200243f2:	d957      	bls.n	200244a4 <HAL_MPI_PSRAM_Init+0x104>
200243f4:	4b46      	ldr	r3, [pc, #280]	@ (20024510 <HAL_MPI_PSRAM_Init+0x170>)
200243f6:	4298      	cmp	r0, r3
200243f8:	d956      	bls.n	200244a8 <HAL_MPI_PSRAM_Init+0x108>
200243fa:	4b46      	ldr	r3, [pc, #280]	@ (20024514 <HAL_MPI_PSRAM_Init+0x174>)
200243fc:	4298      	cmp	r0, r3
200243fe:	bf94      	ite	ls
20024400:	2507      	movls	r5, #7
20024402:	2500      	movhi	r5, #0
20024404:	f04f 0800 	mov.w	r8, #0
20024408:	2707      	movs	r7, #7
2002440a:	f04f 0a03 	mov.w	sl, #3
2002440e:	ea4f 0945 	mov.w	r9, r5, lsl #1
20024412:	4643      	mov	r3, r8
20024414:	f109 32ff 	add.w	r2, r9, #4294967295
20024418:	4639      	mov	r1, r7
2002441a:	4620      	mov	r0, r4
2002441c:	e9cd 7702 	strd	r7, r7, [sp, #8]
20024420:	e9cd 8a00 	strd	r8, sl, [sp]
20024424:	f7fe f8b5 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
20024428:	4641      	mov	r1, r8
2002442a:	4620      	mov	r0, r4
2002442c:	f7fe f8a6 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
20024430:	4643      	mov	r3, r8
20024432:	1e6a      	subs	r2, r5, #1
20024434:	4639      	mov	r1, r7
20024436:	4620      	mov	r0, r4
20024438:	e9cd 7702 	strd	r7, r7, [sp, #8]
2002443c:	e9cd 8a00 	strd	r8, sl, [sp]
20024440:	f7fe f8d0 	bl	200225e4 <HAL_FLASH_CFG_AHB_WCMD>
20024444:	2180      	movs	r1, #128	@ 0x80
20024446:	4620      	mov	r0, r4
20024448:	f7fe f8c0 	bl	200225cc <HAL_FLASH_SET_AHB_WCMD>
2002444c:	462b      	mov	r3, r5
2002444e:	464a      	mov	r2, r9
20024450:	2101      	movs	r1, #1
20024452:	4620      	mov	r0, r4
20024454:	f7ff fd08 	bl	20023e68 <HAL_MPI_SET_FIXLAT>
20024458:	f64f 71ff 	movw	r1, #65535	@ 0xffff
2002445c:	4620      	mov	r0, r4
2002445e:	f7fe fa75 	bl	2002294c <HAL_FLASH_SET_WDT>
20024462:	4630      	mov	r0, r6
20024464:	b004      	add	sp, #16
20024466:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
2002446a:	4620      	mov	r0, r4
2002446c:	f7ff fe6a 	bl	20024144 <HAL_LEGACY_PSRAM_Init>
20024470:	4620      	mov	r0, r4
20024472:	f7ff fd6c 	bl	20023f4e <HAL_LEGACY_CFG_READ>
20024476:	4620      	mov	r0, r4
20024478:	f7ff fd84 	bl	20023f84 <HAL_LEGACY_CFG_WRITE>
2002447c:	2600      	movs	r6, #0
2002447e:	e7eb      	b.n	20024458 <HAL_MPI_PSRAM_Init+0xb8>
20024480:	4620      	mov	r0, r4
20024482:	f7ff fddb 	bl	2002403c <HAL_OPI_PSRAM_Init>
20024486:	2243      	movs	r2, #67	@ 0x43
20024488:	4606      	mov	r6, r0
2002448a:	2108      	movs	r1, #8
2002448c:	4620      	mov	r0, r4
2002448e:	f7ff fcc7 	bl	20023e20 <HAL_MPI_MR_WRITE>
20024492:	2101      	movs	r1, #1
20024494:	4620      	mov	r0, r4
20024496:	f7fe fa0f 	bl	200228b8 <HAL_FLASH_SET_X16_MODE>
2002449a:	e799      	b.n	200243d0 <HAL_MPI_PSRAM_Init+0x30>
2002449c:	2503      	movs	r5, #3
2002449e:	e7b1      	b.n	20024404 <HAL_MPI_PSRAM_Init+0x64>
200244a0:	2504      	movs	r5, #4
200244a2:	e7af      	b.n	20024404 <HAL_MPI_PSRAM_Init+0x64>
200244a4:	2505      	movs	r5, #5
200244a6:	e7ad      	b.n	20024404 <HAL_MPI_PSRAM_Init+0x64>
200244a8:	2506      	movs	r5, #6
200244aa:	e7ab      	b.n	20024404 <HAL_MPI_PSRAM_Init+0x64>
200244ac:	4620      	mov	r0, r4
200244ae:	f7ff ff1f 	bl	200242f0 <HAL_HYPER_PSRAM_Init>
200244b2:	4620      	mov	r0, r4
200244b4:	f7ff ff50 	bl	20024358 <HAL_HYPER_CFG_READ>
200244b8:	4620      	mov	r0, r4
200244ba:	f7ff ff5f 	bl	2002437c <HAL_HYPER_CFG_WRITE>
200244be:	e7dd      	b.n	2002447c <HAL_MPI_PSRAM_Init+0xdc>
200244c0:	2600      	movs	r6, #0
200244c2:	2503      	movs	r5, #3
200244c4:	f04f 0801 	mov.w	r8, #1
200244c8:	2702      	movs	r7, #2
200244ca:	4620      	mov	r0, r4
200244cc:	f7ff fc52 	bl	20023d74 <HAL_SPI_PSRAM_Init>
200244d0:	4633      	mov	r3, r6
200244d2:	2206      	movs	r2, #6
200244d4:	4629      	mov	r1, r5
200244d6:	4620      	mov	r0, r4
200244d8:	e9cd 6700 	strd	r6, r7, [sp]
200244dc:	e9cd 5802 	strd	r5, r8, [sp, #8]
200244e0:	f7fe f857 	bl	20022592 <HAL_FLASH_CFG_AHB_RCMD>
200244e4:	21eb      	movs	r1, #235	@ 0xeb
200244e6:	4620      	mov	r0, r4
200244e8:	f7fe f848 	bl	2002257c <HAL_FLASH_SET_AHB_RCMD>
200244ec:	4633      	mov	r3, r6
200244ee:	4632      	mov	r2, r6
200244f0:	4629      	mov	r1, r5
200244f2:	4620      	mov	r0, r4
200244f4:	e9cd 6700 	strd	r6, r7, [sp]
200244f8:	e9cd 5802 	strd	r5, r8, [sp, #8]
200244fc:	f7fe f872 	bl	200225e4 <HAL_FLASH_CFG_AHB_WCMD>
20024500:	2138      	movs	r1, #56	@ 0x38
20024502:	4620      	mov	r0, r4
20024504:	f7fe f862 	bl	200225cc <HAL_FLASH_SET_AHB_WCMD>
20024508:	4606      	mov	r6, r0
2002450a:	e7a5      	b.n	20024458 <HAL_MPI_PSRAM_Init+0xb8>
2002450c:	07de2901 	.word	0x07de2901
20024510:	13c9eb01 	.word	0x13c9eb01
20024514:	17d78401 	.word	0x17d78401

20024518 <HAL_PIN_Set2>:
20024518:	0a03      	lsrs	r3, r0, #8
2002451a:	1e5a      	subs	r2, r3, #1
2002451c:	2a53      	cmp	r2, #83	@ 0x53
2002451e:	b2c0      	uxtb	r0, r0
20024520:	d80e      	bhi.n	20024540 <HAL_PIN_Set2+0x28>
20024522:	4a09      	ldr	r2, [pc, #36]	@ (20024548 <HAL_PIN_Set2+0x30>)
20024524:	009b      	lsls	r3, r3, #2
20024526:	441a      	add	r2, r3
20024528:	6813      	ldr	r3, [r2, #0]
2002452a:	f401 7140 	and.w	r1, r1, #768	@ 0x300
2002452e:	f36f 0309 	bfc	r3, #0, #10
20024532:	430b      	orrs	r3, r1
20024534:	4303      	orrs	r3, r0
20024536:	f443 6380 	orr.w	r3, r3, #1024	@ 0x400
2002453a:	2000      	movs	r0, #0
2002453c:	6013      	str	r3, [r2, #0]
2002453e:	4770      	bx	lr
20024540:	f04f 30ff 	mov.w	r0, #4294967295
20024544:	4770      	bx	lr
20024546:	bf00      	nop
20024548:	50002ffc 	.word	0x50002ffc

2002454c <HAL_PIN_Set>:
2002454c:	3801      	subs	r0, #1
2002454e:	2853      	cmp	r0, #83	@ 0x53
20024550:	b570      	push	{r4, r5, r6, lr}
20024552:	f04f 0400 	mov.w	r4, #0
20024556:	d824      	bhi.n	200245a2 <HAL_PIN_Set+0x56>
20024558:	0083      	lsls	r3, r0, #2
2002455a:	f1a1 0510 	sub.w	r5, r1, #16
2002455e:	f103 43a0 	add.w	r3, r3, #1342177280	@ 0x50000000
20024562:	2dee      	cmp	r5, #238	@ 0xee
20024564:	f503 5340 	add.w	r3, r3, #12288	@ 0x3000
20024568:	d80c      	bhi.n	20024584 <HAL_PIN_Set+0x38>
2002456a:	b2cc      	uxtb	r4, r1
2002456c:	2000      	movs	r0, #0
2002456e:	6819      	ldr	r1, [r3, #0]
20024570:	f402 7240 	and.w	r2, r2, #768	@ 0x300
20024574:	4322      	orrs	r2, r4
20024576:	f36f 0109 	bfc	r1, #0, #10
2002457a:	430a      	orrs	r2, r1
2002457c:	f442 6280 	orr.w	r2, r2, #1024	@ 0x400
20024580:	601a      	str	r2, [r3, #0]
20024582:	bd70      	pop	{r4, r5, r6, pc}
20024584:	4d08      	ldr	r5, [pc, #32]	@ (200245a8 <HAL_PIN_Set+0x5c>)
20024586:	f855 0020 	ldr.w	r0, [r5, r0, lsl #2]
2002458a:	f100 0640 	add.w	r6, r0, #64	@ 0x40
2002458e:	8845      	ldrh	r5, [r0, #2]
20024590:	b13d      	cbz	r5, 200245a2 <HAL_PIN_Set+0x56>
20024592:	428d      	cmp	r5, r1
20024594:	d101      	bne.n	2002459a <HAL_PIN_Set+0x4e>
20024596:	7804      	ldrb	r4, [r0, #0]
20024598:	e7e8      	b.n	2002456c <HAL_PIN_Set+0x20>
2002459a:	3004      	adds	r0, #4
2002459c:	42b0      	cmp	r0, r6
2002459e:	d1f6      	bne.n	2002458e <HAL_PIN_Set+0x42>
200245a0:	e7e4      	b.n	2002456c <HAL_PIN_Set+0x20>
200245a2:	f04f 30ff 	mov.w	r0, #4294967295
200245a6:	e7ec      	b.n	20024582 <HAL_PIN_Set+0x36>
200245a8:	20027214 	.word	0x20027214

200245ac <HAL_PIN_Set_DS0>:
200245ac:	2854      	cmp	r0, #84	@ 0x54
200245ae:	dc0e      	bgt.n	200245ce <HAL_PIN_Set_DS0+0x22>
200245b0:	b168      	cbz	r0, 200245ce <HAL_PIN_Set_DS0+0x22>
200245b2:	4b08      	ldr	r3, [pc, #32]	@ (200245d4 <HAL_PIN_Set_DS0+0x28>)
200245b4:	0080      	lsls	r0, r0, #2
200245b6:	4403      	add	r3, r0
200245b8:	b12a      	cbz	r2, 200245c6 <HAL_PIN_Set_DS0+0x1a>
200245ba:	681a      	ldr	r2, [r3, #0]
200245bc:	f442 5200 	orr.w	r2, r2, #8192	@ 0x2000
200245c0:	2000      	movs	r0, #0
200245c2:	601a      	str	r2, [r3, #0]
200245c4:	4770      	bx	lr
200245c6:	681a      	ldr	r2, [r3, #0]
200245c8:	f422 5200 	bic.w	r2, r2, #8192	@ 0x2000
200245cc:	e7f8      	b.n	200245c0 <HAL_PIN_Set_DS0+0x14>
200245ce:	f04f 30ff 	mov.w	r0, #4294967295
200245d2:	4770      	bx	lr
200245d4:	50002ffc 	.word	0x50002ffc

200245d8 <HAL_PIN_Set_DS1>:
200245d8:	2854      	cmp	r0, #84	@ 0x54
200245da:	dc0e      	bgt.n	200245fa <HAL_PIN_Set_DS1+0x22>
200245dc:	b168      	cbz	r0, 200245fa <HAL_PIN_Set_DS1+0x22>
200245de:	4b08      	ldr	r3, [pc, #32]	@ (20024600 <HAL_PIN_Set_DS1+0x28>)
200245e0:	0080      	lsls	r0, r0, #2
200245e2:	4403      	add	r3, r0
200245e4:	b12a      	cbz	r2, 200245f2 <HAL_PIN_Set_DS1+0x1a>
200245e6:	681a      	ldr	r2, [r3, #0]
200245e8:	f442 4280 	orr.w	r2, r2, #16384	@ 0x4000
200245ec:	2000      	movs	r0, #0
200245ee:	601a      	str	r2, [r3, #0]
200245f0:	4770      	bx	lr
200245f2:	681a      	ldr	r2, [r3, #0]
200245f4:	f422 4280 	bic.w	r2, r2, #16384	@ 0x4000
200245f8:	e7f8      	b.n	200245ec <HAL_PIN_Set_DS1+0x14>
200245fa:	f04f 30ff 	mov.w	r0, #4294967295
200245fe:	4770      	bx	lr
20024600:	50002ffc 	.word	0x50002ffc

20024604 <HAL_PMU_EnableDLL>:
20024604:	4b05      	ldr	r3, [pc, #20]	@ (2002461c <HAL_PMU_EnableDLL+0x18>)
20024606:	6eda      	ldr	r2, [r3, #108]	@ 0x6c
20024608:	b120      	cbz	r0, 20024614 <HAL_PMU_EnableDLL+0x10>
2002460a:	f042 0220 	orr.w	r2, r2, #32
2002460e:	2000      	movs	r0, #0
20024610:	66da      	str	r2, [r3, #108]	@ 0x6c
20024612:	4770      	bx	lr
20024614:	f022 0220 	bic.w	r2, r2, #32
20024618:	e7f9      	b.n	2002460e <HAL_PMU_EnableDLL+0xa>
2002461a:	bf00      	nop
2002461c:	500ca000 	.word	0x500ca000

20024620 <HAL_PMU_LoadCalData>:
20024620:	b510      	push	{r4, lr}
20024622:	4c27      	ldr	r4, [pc, #156]	@ (200246c0 <HAL_PMU_LoadCalData+0xa0>)
20024624:	220f      	movs	r2, #15
20024626:	4621      	mov	r1, r4
20024628:	2006      	movs	r0, #6
2002462a:	f000 fb97 	bl	20024d5c <BSP_CONFIG_get>
2002462e:	2800      	cmp	r0, #0
20024630:	dd44      	ble.n	200246bc <HAL_PMU_LoadCalData+0x9c>
20024632:	2301      	movs	r3, #1
20024634:	7862      	ldrb	r2, [r4, #1]
20024636:	f804 3c01 	strb.w	r3, [r4, #-1]
2002463a:	7821      	ldrb	r1, [r4, #0]
2002463c:	4b21      	ldr	r3, [pc, #132]	@ (200246c4 <HAL_PMU_LoadCalData+0xa4>)
2002463e:	0792      	lsls	r2, r2, #30
20024640:	6ad8      	ldr	r0, [r3, #44]	@ 0x2c
20024642:	0649      	lsls	r1, r1, #25
20024644:	f001 6160 	and.w	r1, r1, #234881024	@ 0xe000000
20024648:	f002 4280 	and.w	r2, r2, #1073741824	@ 0x40000000
2002464c:	430a      	orrs	r2, r1
2002464e:	f020 419c 	bic.w	r1, r0, #1308622848	@ 0x4e000000
20024652:	430a      	orrs	r2, r1
20024654:	62da      	str	r2, [r3, #44]	@ 0x2c
20024656:	f8d3 2094 	ldr.w	r2, [r3, #148]	@ 0x94
2002465a:	78e1      	ldrb	r1, [r4, #3]
2002465c:	f361 0203 	bfi	r2, r1, #0, #4
20024660:	f8c3 2094 	str.w	r2, [r3, #148]	@ 0x94
20024664:	695a      	ldr	r2, [r3, #20]
20024666:	7921      	ldrb	r1, [r4, #4]
20024668:	f361 228d 	bfi	r2, r1, #10, #4
2002466c:	615a      	str	r2, [r3, #20]
2002466e:	7962      	ldrb	r2, [r4, #5]
20024670:	79a0      	ldrb	r0, [r4, #6]
20024672:	6e19      	ldr	r1, [r3, #96]	@ 0x60
20024674:	00d2      	lsls	r2, r2, #3
20024676:	02c0      	lsls	r0, r0, #11
20024678:	f002 0278 	and.w	r2, r2, #120	@ 0x78
2002467c:	f400 40f0 	and.w	r0, r0, #30720	@ 0x7800
20024680:	f021 1178 	bic.w	r1, r1, #7864440	@ 0x780078
20024684:	f421 41f0 	bic.w	r1, r1, #30720	@ 0x7800
20024688:	4302      	orrs	r2, r0
2002468a:	430a      	orrs	r2, r1
2002468c:	79e1      	ldrb	r1, [r4, #7]
2002468e:	04c9      	lsls	r1, r1, #19
20024690:	f401 01f0 	and.w	r1, r1, #7864320	@ 0x780000
20024694:	430a      	orrs	r2, r1
20024696:	661a      	str	r2, [r3, #96]	@ 0x60
20024698:	6a59      	ldr	r1, [r3, #36]	@ 0x24
2002469a:	7a22      	ldrb	r2, [r4, #8]
2002469c:	f021 0127 	bic.w	r1, r1, #39	@ 0x27
200246a0:	f002 0207 	and.w	r2, r2, #7
200246a4:	430a      	orrs	r2, r1
200246a6:	7a61      	ldrb	r1, [r4, #9]
200246a8:	0149      	lsls	r1, r1, #5
200246aa:	f001 0120 	and.w	r1, r1, #32
200246ae:	430a      	orrs	r2, r1
200246b0:	625a      	str	r2, [r3, #36]	@ 0x24
200246b2:	6a9a      	ldr	r2, [r3, #40]	@ 0x28
200246b4:	7ba1      	ldrb	r1, [r4, #14]
200246b6:	f361 0203 	bfi	r2, r1, #0, #4
200246ba:	629a      	str	r2, [r3, #40]	@ 0x28
200246bc:	bd10      	pop	{r4, pc}
200246be:	bf00      	nop
200246c0:	2004ca9d 	.word	0x2004ca9d
200246c4:	500ca000 	.word	0x500ca000

200246c8 <HAL_RCC_HCPU_ConfigSxModeVolt>:
200246c8:	b507      	push	{r0, r1, r2, lr}
200246ca:	4a13      	ldr	r2, [pc, #76]	@ (20024718 <HAL_RCC_HCPU_ConfigSxModeVolt+0x50>)
200246cc:	4913      	ldr	r1, [pc, #76]	@ (2002471c <HAL_RCC_HCPU_ConfigSxModeVolt+0x54>)
200246ce:	eb02 02c0 	add.w	r2, r2, r0, lsl #3
200246d2:	f8d1 3098 	ldr.w	r3, [r1, #152]	@ 0x98
200246d6:	7892      	ldrb	r2, [r2, #2]
200246d8:	2802      	cmp	r0, #2
200246da:	f362 0304 	bfi	r3, r2, #0, #5
200246de:	f8c1 3098 	str.w	r3, [r1, #152]	@ 0x98
200246e2:	f10d 0007 	add.w	r0, sp, #7
200246e6:	d111      	bne.n	2002470c <HAL_RCC_HCPU_ConfigSxModeVolt+0x44>
200246e8:	f003 fdbe 	bl	20028268 <HAL_PMU_GetHpsysVoutRef>
200246ec:	b110      	cbz	r0, 200246f4 <HAL_RCC_HCPU_ConfigSxModeVolt+0x2c>
200246ee:	230b      	movs	r3, #11
200246f0:	f88d 3007 	strb.w	r3, [sp, #7]
200246f4:	4a09      	ldr	r2, [pc, #36]	@ (2002471c <HAL_RCC_HCPU_ConfigSxModeVolt+0x54>)
200246f6:	f89d 1007 	ldrb.w	r1, [sp, #7]
200246fa:	f8d2 3090 	ldr.w	r3, [r2, #144]	@ 0x90
200246fe:	f361 0303 	bfi	r3, r1, #0, #4
20024702:	f8c2 3090 	str.w	r3, [r2, #144]	@ 0x90
20024706:	b003      	add	sp, #12
20024708:	f85d fb04 	ldr.w	pc, [sp], #4
2002470c:	f003 fdb8 	bl	20028280 <HAL_PMU_GetHpsysVoutRef2>
20024710:	2800      	cmp	r0, #0
20024712:	d0ef      	beq.n	200246f4 <HAL_RCC_HCPU_ConfigSxModeVolt+0x2c>
20024714:	230e      	movs	r3, #14
20024716:	e7eb      	b.n	200246f0 <HAL_RCC_HCPU_ConfigSxModeVolt+0x28>
20024718:	20027838 	.word	0x20027838
2002471c:	500ca000 	.word	0x500ca000

20024720 <HAL_RCC_HCPU_GetClockSrc>:
20024720:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
20024724:	2810      	cmp	r0, #16
20024726:	6a1a      	ldr	r2, [r3, #32]
20024728:	d80c      	bhi.n	20024744 <HAL_RCC_HCPU_GetClockSrc+0x24>
2002472a:	4b07      	ldr	r3, [pc, #28]	@ (20024748 <HAL_RCC_HCPU_GetClockSrc+0x28>)
2002472c:	40c3      	lsrs	r3, r0
2002472e:	f013 0f01 	tst.w	r3, #1
20024732:	bf0c      	ite	eq
20024734:	2301      	moveq	r3, #1
20024736:	2303      	movne	r3, #3
20024738:	4083      	lsls	r3, r0
2002473a:	4013      	ands	r3, r2
2002473c:	fa23 f000 	lsr.w	r0, r3, r0
20024740:	b2c0      	uxtb	r0, r0
20024742:	4770      	bx	lr
20024744:	2301      	movs	r3, #1
20024746:	e7f7      	b.n	20024738 <HAL_RCC_HCPU_GetClockSrc+0x18>
20024748:	00012ff1 	.word	0x00012ff1

2002474c <HAL_RCC_HCPU_GetDLLFreq>:
2002474c:	2801      	cmp	r0, #1
2002474e:	d003      	beq.n	20024758 <HAL_RCC_HCPU_GetDLLFreq+0xc>
20024750:	2802      	cmp	r0, #2
20024752:	d00e      	beq.n	20024772 <HAL_RCC_HCPU_GetDLLFreq+0x26>
20024754:	2000      	movs	r0, #0
20024756:	4770      	bx	lr
20024758:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
2002475c:	6adb      	ldr	r3, [r3, #44]	@ 0x2c
2002475e:	b163      	cbz	r3, 2002477a <HAL_RCC_HCPU_GetDLLFreq+0x2e>
20024760:	f013 0001 	ands.w	r0, r3, #1
20024764:	d00a      	beq.n	2002477c <HAL_RCC_HCPU_GetDLLFreq+0x30>
20024766:	4806      	ldr	r0, [pc, #24]	@ (20024780 <HAL_RCC_HCPU_GetDLLFreq+0x34>)
20024768:	f3c3 0383 	ubfx	r3, r3, #2, #4
2002476c:	fb03 0000 	mla	r0, r3, r0, r0
20024770:	4770      	bx	lr
20024772:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
20024776:	6b1b      	ldr	r3, [r3, #48]	@ 0x30
20024778:	e7f1      	b.n	2002475e <HAL_RCC_HCPU_GetDLLFreq+0x12>
2002477a:	4618      	mov	r0, r3
2002477c:	4770      	bx	lr
2002477e:	bf00      	nop
20024780:	016e3600 	.word	0x016e3600

20024784 <HAL_RCC_HCPU_GetDLL1Freq>:
20024784:	2001      	movs	r0, #1
20024786:	f7ff bfe1 	b.w	2002474c <HAL_RCC_HCPU_GetDLLFreq>
	...

2002478c <HAL_RCC_GetSysCLKFreq.part.0>:
2002478c:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
20024790:	6a1b      	ldr	r3, [r3, #32]
20024792:	f003 0303 	and.w	r3, r3, #3
20024796:	2b03      	cmp	r3, #3
20024798:	d101      	bne.n	2002479e <HAL_RCC_GetSysCLKFreq.part.0+0x12>
2002479a:	f7ff bff3 	b.w	20024784 <HAL_RCC_HCPU_GetDLL1Freq>
2002479e:	4801      	ldr	r0, [pc, #4]	@ (200247a4 <HAL_RCC_GetSysCLKFreq.part.0+0x18>)
200247a0:	4770      	bx	lr
200247a2:	bf00      	nop
200247a4:	02dc6c00 	.word	0x02dc6c00

200247a8 <HAL_RCC_HCPU_GetDLL2Freq>:
200247a8:	2002      	movs	r0, #2
200247aa:	f7ff bfcf 	b.w	2002474c <HAL_RCC_HCPU_GetDLLFreq>

200247ae <HAL_RCC_HCPU_GetDLL3Freq>:
200247ae:	2000      	movs	r0, #0
200247b0:	4770      	bx	lr
	...

200247b4 <HAL_RCC_HCPU_EnableDLL>:
200247b4:	4b1a      	ldr	r3, [pc, #104]	@ (20024820 <HAL_RCC_HCPU_EnableDLL+0x6c>)
200247b6:	f1a1 71b7 	sub.w	r1, r1, #23986176	@ 0x16e0000
200247ba:	f5a1 5158 	sub.w	r1, r1, #13824	@ 0x3600
200247be:	4299      	cmp	r1, r3
200247c0:	b510      	push	{r4, lr}
200247c2:	d82a      	bhi.n	2002481a <HAL_RCC_HCPU_EnableDLL+0x66>
200247c4:	2801      	cmp	r0, #1
200247c6:	d002      	beq.n	200247ce <HAL_RCC_HCPU_EnableDLL+0x1a>
200247c8:	2802      	cmp	r0, #2
200247ca:	d024      	beq.n	20024816 <HAL_RCC_HCPU_EnableDLL+0x62>
200247cc:	e7fe      	b.n	200247cc <HAL_RCC_HCPU_EnableDLL+0x18>
200247ce:	4c15      	ldr	r4, [pc, #84]	@ (20024824 <HAL_RCC_HCPU_EnableDLL+0x70>)
200247d0:	4a15      	ldr	r2, [pc, #84]	@ (20024828 <HAL_RCC_HCPU_EnableDLL+0x74>)
200247d2:	2000      	movs	r0, #0
200247d4:	6c53      	ldr	r3, [r2, #68]	@ 0x44
200247d6:	f043 0301 	orr.w	r3, r3, #1
200247da:	6453      	str	r3, [r2, #68]	@ 0x44
200247dc:	4a13      	ldr	r2, [pc, #76]	@ (2002482c <HAL_RCC_HCPU_EnableDLL+0x78>)
200247de:	6823      	ldr	r3, [r4, #0]
200247e0:	fbb1 f1f2 	udiv	r1, r1, r2
200247e4:	f023 0301 	bic.w	r3, r3, #1
200247e8:	6023      	str	r3, [r4, #0]
200247ea:	6823      	ldr	r3, [r4, #0]
200247ec:	f423 4380 	bic.w	r3, r3, #16384	@ 0x4000
200247f0:	f023 033c 	bic.w	r3, r3, #60	@ 0x3c
200247f4:	ea43 0381 	orr.w	r3, r3, r1, lsl #2
200247f8:	f443 5300 	orr.w	r3, r3, #8192	@ 0x2000
200247fc:	f043 0301 	orr.w	r3, r3, #1
20024800:	6023      	str	r3, [r4, #0]
20024802:	f7fd f942 	bl	20021a8a <HAL_Delay_us>
20024806:	200a      	movs	r0, #10
20024808:	f7fd f93f 	bl	20021a8a <HAL_Delay_us>
2002480c:	6823      	ldr	r3, [r4, #0]
2002480e:	2b00      	cmp	r3, #0
20024810:	dafc      	bge.n	2002480c <HAL_RCC_HCPU_EnableDLL+0x58>
20024812:	2000      	movs	r0, #0
20024814:	bd10      	pop	{r4, pc}
20024816:	4c06      	ldr	r4, [pc, #24]	@ (20024830 <HAL_RCC_HCPU_EnableDLL+0x7c>)
20024818:	e7da      	b.n	200247d0 <HAL_RCC_HCPU_EnableDLL+0x1c>
2002481a:	2001      	movs	r0, #1
2002481c:	e7fa      	b.n	20024814 <HAL_RCC_HCPU_EnableDLL+0x60>
2002481e:	bf00      	nop
20024820:	15752a00 	.word	0x15752a00
20024824:	5000002c 	.word	0x5000002c
20024828:	5000b000 	.word	0x5000b000
2002482c:	016e3600 	.word	0x016e3600
20024830:	50000030 	.word	0x50000030

20024834 <HAL_RCC_HCPU_EnableDLL1>:
20024834:	4601      	mov	r1, r0
20024836:	2001      	movs	r0, #1
20024838:	f7ff bfbc 	b.w	200247b4 <HAL_RCC_HCPU_EnableDLL>

2002483c <HAL_RCC_HCPU_EnableDLL2>:
2002483c:	4601      	mov	r1, r0
2002483e:	2002      	movs	r0, #2
20024840:	f7ff bfb8 	b.w	200247b4 <HAL_RCC_HCPU_EnableDLL>

20024844 <HAL_RCC_HCPU_DisableDLL1>:
20024844:	f04f 42a0 	mov.w	r2, #1342177280	@ 0x50000000
20024848:	6ad3      	ldr	r3, [r2, #44]	@ 0x2c
2002484a:	2000      	movs	r0, #0
2002484c:	f023 0301 	bic.w	r3, r3, #1
20024850:	62d3      	str	r3, [r2, #44]	@ 0x2c
20024852:	4770      	bx	lr

20024854 <HAL_RCC_HCPU_DisableDLL2>:
20024854:	f04f 42a0 	mov.w	r2, #1342177280	@ 0x50000000
20024858:	6b13      	ldr	r3, [r2, #48]	@ 0x30
2002485a:	2000      	movs	r0, #0
2002485c:	f023 0301 	bic.w	r3, r3, #1
20024860:	6313      	str	r3, [r2, #48]	@ 0x30
20024862:	4770      	bx	lr

20024864 <HAL_RCC_GetSysCLKFreq>:
20024864:	2801      	cmp	r0, #1
20024866:	d101      	bne.n	2002486c <HAL_RCC_GetSysCLKFreq+0x8>
20024868:	f7ff bf90 	b.w	2002478c <HAL_RCC_GetSysCLKFreq.part.0>
2002486c:	4800      	ldr	r0, [pc, #0]	@ (20024870 <HAL_RCC_GetSysCLKFreq+0xc>)
2002486e:	4770      	bx	lr
20024870:	02dc6c00 	.word	0x02dc6c00

20024874 <HAL_RCC_GetHCLKFreq>:
20024874:	1e02      	subs	r2, r0, #0
20024876:	bf08      	it	eq
20024878:	2201      	moveq	r2, #1
2002487a:	b508      	push	{r3, lr}
2002487c:	4610      	mov	r0, r2
2002487e:	f7ff fff1 	bl	20024864 <HAL_RCC_GetSysCLKFreq>
20024882:	2a01      	cmp	r2, #1
20024884:	d002      	beq.n	2002488c <HAL_RCC_GetHCLKFreq+0x18>
20024886:	2a02      	cmp	r2, #2
20024888:	d00a      	beq.n	200248a0 <HAL_RCC_GetHCLKFreq+0x2c>
2002488a:	e7fe      	b.n	2002488a <HAL_RCC_GetHCLKFreq+0x16>
2002488c:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
20024890:	6a5b      	ldr	r3, [r3, #36]	@ 0x24
20024892:	b2db      	uxtb	r3, r3
20024894:	2b01      	cmp	r3, #1
20024896:	bfb8      	it	lt
20024898:	2301      	movlt	r3, #1
2002489a:	fbb0 f0f3 	udiv	r0, r0, r3
2002489e:	bd08      	pop	{r3, pc}
200248a0:	f04f 4380 	mov.w	r3, #1073741824	@ 0x40000000
200248a4:	695b      	ldr	r3, [r3, #20]
200248a6:	f003 033f 	and.w	r3, r3, #63	@ 0x3f
200248aa:	e7f3      	b.n	20024894 <HAL_RCC_GetHCLKFreq+0x20>

200248ac <HAL_RCC_HCPU_ClockSelect>:
200248ac:	f04f 43a0 	mov.w	r3, #1342177280	@ 0x50000000
200248b0:	b510      	push	{r4, lr}
200248b2:	2810      	cmp	r0, #16
200248b4:	6a1b      	ldr	r3, [r3, #32]
200248b6:	d817      	bhi.n	200248e8 <HAL_RCC_HCPU_ClockSelect+0x3c>
200248b8:	4a0c      	ldr	r2, [pc, #48]	@ (200248ec <HAL_RCC_HCPU_ClockSelect+0x40>)
200248ba:	40c2      	lsrs	r2, r0
200248bc:	f012 0f01 	tst.w	r2, #1
200248c0:	bf0c      	ite	eq
200248c2:	2201      	moveq	r2, #1
200248c4:	2203      	movne	r2, #3
200248c6:	fa02 f400 	lsl.w	r4, r2, r0
200248ca:	4011      	ands	r1, r2
200248cc:	f04f 42a0 	mov.w	r2, #1342177280	@ 0x50000000
200248d0:	ea23 0304 	bic.w	r3, r3, r4
200248d4:	4081      	lsls	r1, r0
200248d6:	430b      	orrs	r3, r1
200248d8:	6213      	str	r3, [r2, #32]
200248da:	b920      	cbnz	r0, 200248e6 <HAL_RCC_HCPU_ClockSelect+0x3a>
200248dc:	2001      	movs	r0, #1
200248de:	f7ff ffc9 	bl	20024874 <HAL_RCC_GetHCLKFreq>
200248e2:	4b03      	ldr	r3, [pc, #12]	@ (200248f0 <HAL_RCC_HCPU_ClockSelect+0x44>)
200248e4:	6018      	str	r0, [r3, #0]
200248e6:	bd10      	pop	{r4, pc}
200248e8:	2201      	movs	r2, #1
200248ea:	e7ec      	b.n	200248c6 <HAL_RCC_HCPU_ClockSelect+0x1a>
200248ec:	00012ff1 	.word	0x00012ff1
200248f0:	20042c14 	.word	0x20042c14

200248f4 <HAL_RCC_HCPU_SetDiv>:
200248f4:	2800      	cmp	r0, #0
200248f6:	bfd8      	it	le
200248f8:	2000      	movle	r0, #0
200248fa:	b508      	push	{r3, lr}
200248fc:	bfcc      	ite	gt
200248fe:	23ff      	movgt	r3, #255	@ 0xff
20024900:	4603      	movle	r3, r0
20024902:	2900      	cmp	r1, #0
20024904:	db12      	blt.n	2002492c <HAL_RCC_HCPU_SetDiv+0x38>
20024906:	2a00      	cmp	r2, #0
20024908:	f443 63e0 	orr.w	r3, r3, #1792	@ 0x700
2002490c:	ea40 2001 	orr.w	r0, r0, r1, lsl #8
20024910:	da0e      	bge.n	20024930 <HAL_RCC_HCPU_SetDiv+0x3c>
20024912:	f04f 41a0 	mov.w	r1, #1342177280	@ 0x50000000
20024916:	6a4a      	ldr	r2, [r1, #36]	@ 0x24
20024918:	ea22 0303 	bic.w	r3, r2, r3
2002491c:	4303      	orrs	r3, r0
2002491e:	624b      	str	r3, [r1, #36]	@ 0x24
20024920:	2001      	movs	r0, #1
20024922:	f7ff ffa7 	bl	20024874 <HAL_RCC_GetHCLKFreq>
20024926:	4b07      	ldr	r3, [pc, #28]	@ (20024944 <HAL_RCC_HCPU_SetDiv+0x50>)
20024928:	6018      	str	r0, [r3, #0]
2002492a:	bd08      	pop	{r3, pc}
2002492c:	2a00      	cmp	r2, #0
2002492e:	db04      	blt.n	2002493a <HAL_RCC_HCPU_SetDiv+0x46>
20024930:	f443 43e0 	orr.w	r3, r3, #28672	@ 0x7000
20024934:	ea40 3002 	orr.w	r0, r0, r2, lsl #12
20024938:	e7eb      	b.n	20024912 <HAL_RCC_HCPU_SetDiv+0x1e>
2002493a:	2b00      	cmp	r3, #0
2002493c:	d0f0      	beq.n	20024920 <HAL_RCC_HCPU_SetDiv+0x2c>
2002493e:	23ff      	movs	r3, #255	@ 0xff
20024940:	e7e7      	b.n	20024912 <HAL_RCC_HCPU_SetDiv+0x1e>
20024942:	bf00      	nop
20024944:	20042c14 	.word	0x20042c14

20024948 <HAL_RCC_HCPU_SwitchDvfsD2S>:
20024948:	b570      	push	{r4, r5, r6, lr}
2002494a:	460c      	mov	r4, r1
2002494c:	4d19      	ldr	r5, [pc, #100]	@ (200249b4 <HAL_RCC_HCPU_SwitchDvfsD2S+0x6c>)
2002494e:	4606      	mov	r6, r0
20024950:	f7ff feba 	bl	200246c8 <HAL_RCC_HCPU_ConfigSxModeVolt>
20024954:	692b      	ldr	r3, [r5, #16]
20024956:	20fa      	movs	r0, #250	@ 0xfa
20024958:	f023 0301 	bic.w	r3, r3, #1
2002495c:	612b      	str	r3, [r5, #16]
2002495e:	f7fd f894 	bl	20021a8a <HAL_Delay_us>
20024962:	2c30      	cmp	r4, #48	@ 0x30
20024964:	d80d      	bhi.n	20024982 <HAL_RCC_HCPU_SwitchDvfsD2S+0x3a>
20024966:	2100      	movs	r1, #0
20024968:	4608      	mov	r0, r1
2002496a:	f7ff ff9f 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
2002496e:	2030      	movs	r0, #48	@ 0x30
20024970:	2204      	movs	r2, #4
20024972:	2100      	movs	r1, #0
20024974:	fbb0 f0f4 	udiv	r0, r0, r4
20024978:	f7ff ffbc 	bl	200248f4 <HAL_RCC_HCPU_SetDiv>
2002497c:	2400      	movs	r4, #0
2002497e:	4620      	mov	r0, r4
20024980:	bd70      	pop	{r4, r5, r6, pc}
20024982:	f7fd fdc5 	bl	20022510 <HAL_HPAON_EnableXT48>
20024986:	480c      	ldr	r0, [pc, #48]	@ (200249b8 <HAL_RCC_HCPU_SwitchDvfsD2S+0x70>)
20024988:	eb00 00c6 	add.w	r0, r0, r6, lsl #3
2002498c:	6843      	ldr	r3, [r0, #4]
2002498e:	480b      	ldr	r0, [pc, #44]	@ (200249bc <HAL_RCC_HCPU_SwitchDvfsD2S+0x74>)
20024990:	61eb      	str	r3, [r5, #28]
20024992:	4360      	muls	r0, r4
20024994:	f7ff ff4e 	bl	20024834 <HAL_RCC_HCPU_EnableDLL1>
20024998:	4604      	mov	r4, r0
2002499a:	2800      	cmp	r0, #0
2002499c:	d1ef      	bne.n	2002497e <HAL_RCC_HCPU_SwitchDvfsD2S+0x36>
2002499e:	2101      	movs	r1, #1
200249a0:	2206      	movs	r2, #6
200249a2:	4608      	mov	r0, r1
200249a4:	f7ff ffa6 	bl	200248f4 <HAL_RCC_HCPU_SetDiv>
200249a8:	2103      	movs	r1, #3
200249aa:	4620      	mov	r0, r4
200249ac:	f7ff ff7e 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
200249b0:	e7e4      	b.n	2002497c <HAL_RCC_HCPU_SwitchDvfsD2S+0x34>
200249b2:	bf00      	nop
200249b4:	5000b000 	.word	0x5000b000
200249b8:	20027838 	.word	0x20027838
200249bc:	000f4240 	.word	0x000f4240

200249c0 <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0>:
200249c0:	e92d 41f3 	stmdb	sp!, {r0, r1, r4, r5, r6, r7, r8, lr}
200249c4:	4c1d      	ldr	r4, [pc, #116]	@ (20024a3c <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0+0x7c>)
200249c6:	4f1e      	ldr	r7, [pc, #120]	@ (20024a40 <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0+0x80>)
200249c8:	eb04 02c0 	add.w	r2, r4, r0, lsl #3
200249cc:	6b3b      	ldr	r3, [r7, #48]	@ 0x30
200249ce:	7892      	ldrb	r2, [r2, #2]
200249d0:	4605      	mov	r5, r0
200249d2:	f362 4396 	bfi	r3, r2, #18, #5
200249d6:	ea4f 08c0 	mov.w	r8, r0, lsl #3
200249da:	633b      	str	r3, [r7, #48]	@ 0x30
200249dc:	f10d 0007 	add.w	r0, sp, #7
200249e0:	460e      	mov	r6, r1
200249e2:	f003 fc41 	bl	20028268 <HAL_PMU_GetHpsysVoutRef>
200249e6:	b110      	cbz	r0, 200249ee <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0+0x2e>
200249e8:	230b      	movs	r3, #11
200249ea:	f88d 3007 	strb.w	r3, [sp, #7]
200249ee:	f89d 1007 	ldrb.w	r1, [sp, #7]
200249f2:	f914 2035 	ldrsb.w	r2, [r4, r5, lsl #3]
200249f6:	6d3b      	ldr	r3, [r7, #80]	@ 0x50
200249f8:	440a      	add	r2, r1
200249fa:	2100      	movs	r1, #0
200249fc:	f362 0385 	bfi	r3, r2, #2, #4
20024a00:	4608      	mov	r0, r1
20024a02:	653b      	str	r3, [r7, #80]	@ 0x50
20024a04:	f7ff ff52 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20024a08:	2e30      	cmp	r6, #48	@ 0x30
20024a0a:	d900      	bls.n	20024a0e <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0+0x4e>
20024a0c:	e7fe      	b.n	20024a0c <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0+0x4c>
20024a0e:	2030      	movs	r0, #48	@ 0x30
20024a10:	2204      	movs	r2, #4
20024a12:	2100      	movs	r1, #0
20024a14:	fbb0 f0f6 	udiv	r0, r0, r6
20024a18:	f7ff ff6c 	bl	200248f4 <HAL_RCC_HCPU_SetDiv>
20024a1c:	f7ff ff12 	bl	20024844 <HAL_RCC_HCPU_DisableDLL1>
20024a20:	f7fd fd82 	bl	20022528 <HAL_HPAON_DisableXT48>
20024a24:	4444      	add	r4, r8
20024a26:	4b07      	ldr	r3, [pc, #28]	@ (20024a44 <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0+0x84>)
20024a28:	6862      	ldr	r2, [r4, #4]
20024a2a:	61da      	str	r2, [r3, #28]
20024a2c:	691a      	ldr	r2, [r3, #16]
20024a2e:	f042 0201 	orr.w	r2, r2, #1
20024a32:	611a      	str	r2, [r3, #16]
20024a34:	b002      	add	sp, #8
20024a36:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
20024a3a:	bf00      	nop
20024a3c:	20027838 	.word	0x20027838
20024a40:	500ca000 	.word	0x500ca000
20024a44:	5000b000 	.word	0x5000b000

20024a48 <HAL_RCC_HCPU_ConfigDvfs>:
20024a48:	b570      	push	{r4, r5, r6, lr}
20024a4a:	4e31      	ldr	r6, [pc, #196]	@ (20024b10 <HAL_RCC_HCPU_ConfigDvfs+0xc8>)
20024a4c:	4605      	mov	r5, r0
20024a4e:	7833      	ldrb	r3, [r6, #0]
20024a50:	460c      	mov	r4, r1
20024a52:	2b01      	cmp	r3, #1
20024a54:	d943      	bls.n	20024ade <HAL_RCC_HCPU_ConfigDvfs+0x96>
20024a56:	3b02      	subs	r3, #2
20024a58:	2b01      	cmp	r3, #1
20024a5a:	d902      	bls.n	20024a62 <HAL_RCC_HCPU_ConfigDvfs+0x1a>
20024a5c:	2501      	movs	r5, #1
20024a5e:	4628      	mov	r0, r5
20024a60:	bd70      	pop	{r4, r5, r6, pc}
20024a62:	4b2c      	ldr	r3, [pc, #176]	@ (20024b14 <HAL_RCC_HCPU_ConfigDvfs+0xcc>)
20024a64:	f853 2021 	ldr.w	r2, [r3, r1, lsl #2]
20024a68:	f7ff fe9e 	bl	200247a8 <HAL_RCC_HCPU_GetDLL2Freq>
20024a6c:	4290      	cmp	r0, r2
20024a6e:	d8f5      	bhi.n	20024a5c <HAL_RCC_HCPU_ConfigDvfs+0x14>
20024a70:	2901      	cmp	r1, #1
20024a72:	d805      	bhi.n	20024a80 <HAL_RCC_HCPU_ConfigDvfs+0x38>
20024a74:	4629      	mov	r1, r5
20024a76:	4620      	mov	r0, r4
20024a78:	f7ff ffa2 	bl	200249c0 <HAL_RCC_HCPU_SwitchDvfsS2D.isra.0>
20024a7c:	2500      	movs	r5, #0
20024a7e:	e035      	b.n	20024aec <HAL_RCC_HCPU_ConfigDvfs+0xa4>
20024a80:	2100      	movs	r1, #0
20024a82:	4608      	mov	r0, r1
20024a84:	f7ff ff12 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20024a88:	4620      	mov	r0, r4
20024a8a:	f7ff fe1d 	bl	200246c8 <HAL_RCC_HCPU_ConfigSxModeVolt>
20024a8e:	20fa      	movs	r0, #250	@ 0xfa
20024a90:	f7fc fffb 	bl	20021a8a <HAL_Delay_us>
20024a94:	f7ff fed6 	bl	20024844 <HAL_RCC_HCPU_DisableDLL1>
20024a98:	2d30      	cmp	r5, #48	@ 0x30
20024a9a:	d80d      	bhi.n	20024ab8 <HAL_RCC_HCPU_ConfigDvfs+0x70>
20024a9c:	f7fd fd44 	bl	20022528 <HAL_HPAON_DisableXT48>
20024aa0:	2100      	movs	r1, #0
20024aa2:	4608      	mov	r0, r1
20024aa4:	f7ff ff02 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20024aa8:	2204      	movs	r2, #4
20024aaa:	2100      	movs	r1, #0
20024aac:	2030      	movs	r0, #48	@ 0x30
20024aae:	fbb0 f0f5 	udiv	r0, r0, r5
20024ab2:	f7ff ff1f 	bl	200248f4 <HAL_RCC_HCPU_SetDiv>
20024ab6:	e7e1      	b.n	20024a7c <HAL_RCC_HCPU_ConfigDvfs+0x34>
20024ab8:	f7fd fd2a 	bl	20022510 <HAL_HPAON_EnableXT48>
20024abc:	4816      	ldr	r0, [pc, #88]	@ (20024b18 <HAL_RCC_HCPU_ConfigDvfs+0xd0>)
20024abe:	4368      	muls	r0, r5
20024ac0:	f7ff feb8 	bl	20024834 <HAL_RCC_HCPU_EnableDLL1>
20024ac4:	4605      	mov	r5, r0
20024ac6:	2800      	cmp	r0, #0
20024ac8:	d1c8      	bne.n	20024a5c <HAL_RCC_HCPU_ConfigDvfs+0x14>
20024aca:	2101      	movs	r1, #1
20024acc:	2206      	movs	r2, #6
20024ace:	4608      	mov	r0, r1
20024ad0:	f7ff ff10 	bl	200248f4 <HAL_RCC_HCPU_SetDiv>
20024ad4:	2103      	movs	r1, #3
20024ad6:	4628      	mov	r0, r5
20024ad8:	f7ff fee8 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20024adc:	e7ce      	b.n	20024a7c <HAL_RCC_HCPU_ConfigDvfs+0x34>
20024ade:	2901      	cmp	r1, #1
20024ae0:	d909      	bls.n	20024af6 <HAL_RCC_HCPU_ConfigDvfs+0xae>
20024ae2:	4601      	mov	r1, r0
20024ae4:	4620      	mov	r0, r4
20024ae6:	f7ff ff2f 	bl	20024948 <HAL_RCC_HCPU_SwitchDvfsD2S>
20024aea:	4605      	mov	r5, r0
20024aec:	2000      	movs	r0, #0
20024aee:	7034      	strb	r4, [r6, #0]
20024af0:	f7fc ffcb 	bl	20021a8a <HAL_Delay_us>
20024af4:	e7b3      	b.n	20024a5e <HAL_RCC_HCPU_ConfigDvfs+0x16>
20024af6:	428b      	cmp	r3, r1
20024af8:	d103      	bne.n	20024b02 <HAL_RCC_HCPU_ConfigDvfs+0xba>
20024afa:	f04f 32ff 	mov.w	r2, #4294967295
20024afe:	4611      	mov	r1, r2
20024b00:	e7d4      	b.n	20024aac <HAL_RCC_HCPU_ConfigDvfs+0x64>
20024b02:	2190      	movs	r1, #144	@ 0x90
20024b04:	2002      	movs	r0, #2
20024b06:	f7ff ff1f 	bl	20024948 <HAL_RCC_HCPU_SwitchDvfsD2S>
20024b0a:	2800      	cmp	r0, #0
20024b0c:	d1a6      	bne.n	20024a5c <HAL_RCC_HCPU_ConfigDvfs+0x14>
20024b0e:	e7b1      	b.n	20024a74 <HAL_RCC_HCPU_ConfigDvfs+0x2c>
20024b10:	20042c18 	.word	0x20042c18
20024b14:	20027828 	.word	0x20027828
20024b18:	000f4240 	.word	0x000f4240

20024b1c <HAL_RCC_EnableModule>:
20024b1c:	1c43      	adds	r3, r0, #1
20024b1e:	d014      	beq.n	20024b4a <HAL_RCC_EnableModule+0x2e>
20024b20:	f010 0fe0 	tst.w	r0, #224	@ 0xe0
20024b24:	b282      	uxth	r2, r0
20024b26:	d000      	beq.n	20024b2a <HAL_RCC_EnableModule+0xe>
20024b28:	e7fe      	b.n	20024b28 <HAL_RCC_EnableModule+0xc>
20024b2a:	f410 6f40 	tst.w	r0, #3072	@ 0xc00
20024b2e:	f3c0 2181 	ubfx	r1, r0, #10, #2
20024b32:	f3c0 2301 	ubfx	r3, r0, #8, #2
20024b36:	b2d2      	uxtb	r2, r2
20024b38:	d108      	bne.n	20024b4c <HAL_RCC_EnableModule+0x30>
20024b3a:	009b      	lsls	r3, r3, #2
20024b3c:	f103 43a0 	add.w	r3, r3, #1342177280	@ 0x50000000
20024b40:	3310      	adds	r3, #16
20024b42:	2101      	movs	r1, #1
20024b44:	fa01 f202 	lsl.w	r2, r1, r2
20024b48:	601a      	str	r2, [r3, #0]
20024b4a:	4770      	bx	lr
20024b4c:	2901      	cmp	r1, #1
20024b4e:	d104      	bne.n	20024b5a <HAL_RCC_EnableModule+0x3e>
20024b50:	009b      	lsls	r3, r3, #2
20024b52:	f103 4380 	add.w	r3, r3, #1073741824	@ 0x40000000
20024b56:	3308      	adds	r3, #8
20024b58:	e7f3      	b.n	20024b42 <HAL_RCC_EnableModule+0x26>
20024b5a:	2902      	cmp	r1, #2
20024b5c:	d108      	bne.n	20024b70 <HAL_RCC_EnableModule+0x54>
20024b5e:	2301      	movs	r3, #1
20024b60:	4904      	ldr	r1, [pc, #16]	@ (20024b74 <HAL_RCC_EnableModule+0x58>)
20024b62:	4093      	lsls	r3, r2
20024b64:	f8d1 00ac 	ldr.w	r0, [r1, #172]	@ 0xac
20024b68:	4303      	orrs	r3, r0
20024b6a:	f8c1 30ac 	str.w	r3, [r1, #172]	@ 0xac
20024b6e:	4770      	bx	lr
20024b70:	e7fe      	b.n	20024b70 <HAL_RCC_EnableModule+0x54>
20024b72:	bf00      	nop
20024b74:	50002000 	.word	0x50002000

20024b78 <HAL_RCC_HCPU_ConfigHCLK>:
20024b78:	28f0      	cmp	r0, #240	@ 0xf0
20024b7a:	d80d      	bhi.n	20024b98 <HAL_RCC_HCPU_ConfigHCLK+0x20>
20024b7c:	2890      	cmp	r0, #144	@ 0x90
20024b7e:	d807      	bhi.n	20024b90 <HAL_RCC_HCPU_ConfigHCLK+0x18>
20024b80:	2830      	cmp	r0, #48	@ 0x30
20024b82:	d807      	bhi.n	20024b94 <HAL_RCC_HCPU_ConfigHCLK+0x1c>
20024b84:	2818      	cmp	r0, #24
20024b86:	bf94      	ite	ls
20024b88:	2100      	movls	r1, #0
20024b8a:	2101      	movhi	r1, #1
20024b8c:	f7ff bf5c 	b.w	20024a48 <HAL_RCC_HCPU_ConfigDvfs>
20024b90:	2103      	movs	r1, #3
20024b92:	e7fb      	b.n	20024b8c <HAL_RCC_HCPU_ConfigHCLK+0x14>
20024b94:	2102      	movs	r1, #2
20024b96:	e7f9      	b.n	20024b8c <HAL_RCC_HCPU_ConfigHCLK+0x14>
20024b98:	2001      	movs	r0, #1
20024b9a:	4770      	bx	lr

20024b9c <BSP_OTP_CFG_READ.part.0>:
20024b9c:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20024b9e:	4606      	mov	r6, r0
20024ba0:	2500      	movs	r5, #0
20024ba2:	4608      	mov	r0, r1
20024ba4:	9f06      	ldr	r7, [sp, #24]
20024ba6:	5d59      	ldrb	r1, [r3, r5]
20024ba8:	29ff      	cmp	r1, #255	@ 0xff
20024baa:	d101      	bne.n	20024bb0 <BSP_OTP_CFG_READ.part.0+0x14>
20024bac:	2400      	movs	r4, #0
20024bae:	e013      	b.n	20024bd8 <BSP_OTP_CFG_READ.part.0+0x3c>
20024bb0:	195c      	adds	r4, r3, r5
20024bb2:	42b1      	cmp	r1, r6
20024bb4:	7864      	ldrb	r4, [r4, #1]
20024bb6:	d006      	beq.n	20024bc6 <BSP_OTP_CFG_READ.part.0+0x2a>
20024bb8:	1961      	adds	r1, r4, r5
20024bba:	3102      	adds	r1, #2
20024bbc:	42b9      	cmp	r1, r7
20024bbe:	daf5      	bge.n	20024bac <BSP_OTP_CFG_READ.part.0+0x10>
20024bc0:	3402      	adds	r4, #2
20024bc2:	4425      	add	r5, r4
20024bc4:	e7ef      	b.n	20024ba6 <BSP_OTP_CFG_READ.part.0+0xa>
20024bc6:	b13c      	cbz	r4, 20024bd8 <BSP_OTP_CFG_READ.part.0+0x3c>
20024bc8:	4294      	cmp	r4, r2
20024bca:	bfa8      	it	ge
20024bcc:	4614      	movge	r4, r2
20024bce:	3502      	adds	r5, #2
20024bd0:	4622      	mov	r2, r4
20024bd2:	1959      	adds	r1, r3, r5
20024bd4:	f001 fc2d 	bl	20026432 <memcpy>
20024bd8:	b2e0      	uxtb	r0, r4
20024bda:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}

20024bdc <BSP_OTP_CFG_READ>:
20024bdc:	b410      	push	{r4}
20024bde:	b11b      	cbz	r3, 20024be8 <BSP_OTP_CFG_READ+0xc>
20024be0:	f85d 4b04 	ldr.w	r4, [sp], #4
20024be4:	f7ff bfda 	b.w	20024b9c <BSP_OTP_CFG_READ.part.0>
20024be8:	4618      	mov	r0, r3
20024bea:	f85d 4b04 	ldr.w	r4, [sp], #4
20024bee:	4770      	bx	lr

20024bf0 <BSP_OTP_ReadCfg>:
20024bf0:	b5f7      	push	{r0, r1, r2, r4, r5, r6, r7, lr}
20024bf2:	9f08      	ldr	r7, [sp, #32]
20024bf4:	4604      	mov	r4, r0
20024bf6:	9700      	str	r7, [sp, #0]
20024bf8:	460d      	mov	r5, r1
20024bfa:	4616      	mov	r6, r2
20024bfc:	f7ff ffee 	bl	20024bdc <BSP_OTP_CFG_READ>
20024c00:	b998      	cbnz	r0, 20024c2a <BSP_OTP_ReadCfg+0x3a>
20024c02:	f44f 7780 	mov.w	r7, #256	@ 0x100
20024c06:	4632      	mov	r2, r6
20024c08:	4629      	mov	r1, r5
20024c0a:	4620      	mov	r0, r4
20024c0c:	4b08      	ldr	r3, [pc, #32]	@ (20024c30 <BSP_OTP_ReadCfg+0x40>)
20024c0e:	9700      	str	r7, [sp, #0]
20024c10:	f7ff ffc4 	bl	20024b9c <BSP_OTP_CFG_READ.part.0>
20024c14:	b948      	cbnz	r0, 20024c2a <BSP_OTP_ReadCfg+0x3a>
20024c16:	4632      	mov	r2, r6
20024c18:	4629      	mov	r1, r5
20024c1a:	4620      	mov	r0, r4
20024c1c:	4b05      	ldr	r3, [pc, #20]	@ (20024c34 <BSP_OTP_ReadCfg+0x44>)
20024c1e:	9708      	str	r7, [sp, #32]
20024c20:	b003      	add	sp, #12
20024c22:	e8bd 40f0 	ldmia.w	sp!, {r4, r5, r6, r7, lr}
20024c26:	f7ff bfb9 	b.w	20024b9c <BSP_OTP_CFG_READ.part.0>
20024c2a:	b003      	add	sp, #12
20024c2c:	bdf0      	pop	{r4, r5, r6, r7, pc}
20024c2e:	bf00      	nop
20024c30:	2004cbac 	.word	0x2004cbac
20024c34:	2004caac 	.word	0x2004caac

20024c38 <BSP_GetFlashByAddr>:
20024c38:	f100 4370 	add.w	r3, r0, #4026531840	@ 0xf0000000
20024c3c:	f1b3 7f00 	cmp.w	r3, #33554432	@ 0x2000000
20024c40:	d30c      	bcc.n	20024c5c <BSP_GetFlashByAddr+0x24>
20024c42:	f100 436e 	add.w	r3, r0, #3992977408	@ 0xee000000
20024c46:	f1b3 7f00 	cmp.w	r3, #33554432	@ 0x2000000
20024c4a:	d309      	bcc.n	20024c60 <BSP_GetFlashByAddr+0x28>
20024c4c:	f100 406c 	add.w	r0, r0, #3959422976	@ 0xec000000
20024c50:	f1b0 6f40 	cmp.w	r0, #201326592	@ 0xc000000
20024c54:	4803      	ldr	r0, [pc, #12]	@ (20024c64 <BSP_GetFlashByAddr+0x2c>)
20024c56:	bf28      	it	cs
20024c58:	2000      	movcs	r0, #0
20024c5a:	4770      	bx	lr
20024c5c:	4802      	ldr	r0, [pc, #8]	@ (20024c68 <BSP_GetFlashByAddr+0x30>)
20024c5e:	4770      	bx	lr
20024c60:	4802      	ldr	r0, [pc, #8]	@ (20024c6c <BSP_GetFlashByAddr+0x34>)
20024c62:	4770      	bx	lr
20024c64:	50043000 	.word	0x50043000
20024c68:	50041000 	.word	0x50041000
20024c6c:	50042000 	.word	0x50042000

20024c70 <BSP_Get_UserOTP_Cache>:
20024c70:	4800      	ldr	r0, [pc, #0]	@ (20024c74 <BSP_Get_UserOTP_Cache+0x4>)
20024c72:	4770      	bx	lr
20024c74:	2004cbac 	.word	0x2004cbac

20024c78 <BSP_Get_CustOTP_Cache>:
20024c78:	4800      	ldr	r0, [pc, #0]	@ (20024c7c <BSP_Get_CustOTP_Cache+0x4>)
20024c7a:	4770      	bx	lr
20024c7c:	2004caac 	.word	0x2004caac

20024c80 <BSP_System_Config>:
20024c80:	b570      	push	{r4, r5, r6, lr}
20024c82:	b09c      	sub	sp, #112	@ 0x70
20024c84:	f7fd fbea 	bl	2002245c <HAL_EFUSE_Init>
20024c88:	4604      	mov	r4, r0
20024c8a:	2800      	cmp	r0, #0
20024c8c:	d160      	bne.n	20024d50 <BSP_System_Config+0xd0>
20024c8e:	f7fc fefc 	bl	20021a8a <HAL_Delay_us>
20024c92:	200a      	movs	r0, #10
20024c94:	f7fc fef9 	bl	20021a8a <HAL_Delay_us>
20024c98:	2220      	movs	r2, #32
20024c9a:	4621      	mov	r1, r4
20024c9c:	482e      	ldr	r0, [pc, #184]	@ (20024d58 <BSP_System_Config+0xd8>)
20024c9e:	f001 fb59 	bl	20026354 <memset>
20024ca2:	2220      	movs	r2, #32
20024ca4:	f44f 7080 	mov.w	r0, #256	@ 0x100
20024ca8:	492b      	ldr	r1, [pc, #172]	@ (20024d58 <BSP_System_Config+0xd8>)
20024caa:	f7fd fbd9 	bl	20022460 <HAL_EFUSE_Read>
20024cae:	2820      	cmp	r0, #32
20024cb0:	4605      	mov	r5, r0
20024cb2:	d14f      	bne.n	20024d54 <BSP_System_Config+0xd4>
20024cb4:	f7ff fcb4 	bl	20024620 <HAL_PMU_LoadCalData>
20024cb8:	f7fc fdaa 	bl	20021810 <BSP_GetOtpBase>
20024cbc:	4606      	mov	r6, r0
20024cbe:	2240      	movs	r2, #64	@ 0x40
20024cc0:	4621      	mov	r1, r4
20024cc2:	a80c      	add	r0, sp, #48	@ 0x30
20024cc4:	f001 fb46 	bl	20026354 <memset>
20024cc8:	4630      	mov	r0, r6
20024cca:	f7ff ffb5 	bl	20024c38 <BSP_GetFlashByAddr>
20024cce:	900c      	str	r0, [sp, #48]	@ 0x30
20024cd0:	b900      	cbnz	r0, 20024cd4 <BSP_System_Config+0x54>
20024cd2:	e7fe      	b.n	20024cd2 <BSP_System_Config+0x52>
20024cd4:	a80c      	add	r0, sp, #48	@ 0x30
20024cd6:	f7fe f8ef 	bl	20022eb8 <HAL_FLASH_PreInit>
20024cda:	b100      	cbz	r0, 20024cde <BSP_System_Config+0x5e>
20024cdc:	e7fe      	b.n	20024cdc <BSP_System_Config+0x5c>
20024cde:	462b      	mov	r3, r5
20024ce0:	f44f 5180 	mov.w	r1, #4096	@ 0x1000
20024ce4:	aa04      	add	r2, sp, #16
20024ce6:	a80c      	add	r0, sp, #48	@ 0x30
20024ce8:	f7fe f957 	bl	20022f9a <HAL_QSPI_READ_OTP>
20024cec:	2800      	cmp	r0, #0
20024cee:	dc00      	bgt.n	20024cf2 <BSP_System_Config+0x72>
20024cf0:	e7fe      	b.n	20024cf0 <BSP_System_Config+0x70>
20024cf2:	f7ff ffbd 	bl	20024c70 <BSP_Get_UserOTP_Cache>
20024cf6:	f44f 7380 	mov.w	r3, #256	@ 0x100
20024cfa:	4602      	mov	r2, r0
20024cfc:	f44f 5100 	mov.w	r1, #8192	@ 0x2000
20024d00:	a80c      	add	r0, sp, #48	@ 0x30
20024d02:	f7fe f94a 	bl	20022f9a <HAL_QSPI_READ_OTP>
20024d06:	2800      	cmp	r0, #0
20024d08:	dc00      	bgt.n	20024d0c <BSP_System_Config+0x8c>
20024d0a:	e7fe      	b.n	20024d0a <BSP_System_Config+0x8a>
20024d0c:	f7ff ffb4 	bl	20024c78 <BSP_Get_CustOTP_Cache>
20024d10:	f44f 7380 	mov.w	r3, #256	@ 0x100
20024d14:	4602      	mov	r2, r0
20024d16:	f44f 5140 	mov.w	r1, #12288	@ 0x3000
20024d1a:	a80c      	add	r0, sp, #48	@ 0x30
20024d1c:	f7fe f93d 	bl	20022f9a <HAL_QSPI_READ_OTP>
20024d20:	2800      	cmp	r0, #0
20024d22:	dc00      	bgt.n	20024d26 <BSP_System_Config+0xa6>
20024d24:	e7fe      	b.n	20024d24 <BSP_System_Config+0xa4>
20024d26:	9000      	str	r0, [sp, #0]
20024d28:	2204      	movs	r2, #4
20024d2a:	2003      	movs	r0, #3
20024d2c:	ab04      	add	r3, sp, #16
20024d2e:	a903      	add	r1, sp, #12
20024d30:	f7ff ff5e 	bl	20024bf0 <BSP_OTP_ReadCfg>
20024d34:	b910      	cbnz	r0, 20024d3c <BSP_System_Config+0xbc>
20024d36:	2000      	movs	r0, #0
20024d38:	b01c      	add	sp, #112	@ 0x70
20024d3a:	bd70      	pop	{r4, r5, r6, pc}
20024d3c:	9803      	ldr	r0, [sp, #12]
20024d3e:	2800      	cmp	r0, #0
20024d40:	d0f9      	beq.n	20024d36 <BSP_System_Config+0xb6>
20024d42:	f240 33ff 	movw	r3, #1023	@ 0x3ff
20024d46:	4298      	cmp	r0, r3
20024d48:	d0f5      	beq.n	20024d36 <BSP_System_Config+0xb6>
20024d4a:	f003 fad5 	bl	200282f8 <BSP_HxtCbank_Config>
20024d4e:	e7f2      	b.n	20024d36 <BSP_System_Config+0xb6>
20024d50:	2001      	movs	r0, #1
20024d52:	e7f1      	b.n	20024d38 <BSP_System_Config+0xb8>
20024d54:	2002      	movs	r0, #2
20024d56:	e7ef      	b.n	20024d38 <BSP_System_Config+0xb8>
20024d58:	2004ccac 	.word	0x2004ccac

20024d5c <BSP_CONFIG_get>:
20024d5c:	b5f0      	push	{r4, r5, r6, r7, lr}
20024d5e:	4604      	mov	r4, r0
20024d60:	4610      	mov	r0, r2
20024d62:	b109      	cbz	r1, 20024d68 <BSP_CONFIG_get+0xc>
20024d64:	2a00      	cmp	r2, #0
20024d66:	dc01      	bgt.n	20024d6c <BSP_CONFIG_get+0x10>
20024d68:	2000      	movs	r0, #0
20024d6a:	bdf0      	pop	{r4, r5, r6, r7, pc}
20024d6c:	4b56      	ldr	r3, [pc, #344]	@ (20024ec8 <BSP_CONFIG_get+0x16c>)
20024d6e:	781a      	ldrb	r2, [r3, #0]
20024d70:	2a00      	cmp	r2, #0
20024d72:	d0f9      	beq.n	20024d68 <BSP_CONFIG_get+0xc>
20024d74:	2c04      	cmp	r4, #4
20024d76:	d152      	bne.n	20024e1e <BSP_CONFIG_get+0xc2>
20024d78:	280d      	cmp	r0, #13
20024d7a:	ddf5      	ble.n	20024d68 <BSP_CONFIG_get+0xc>
20024d7c:	795a      	ldrb	r2, [r3, #5]
20024d7e:	f893 c004 	ldrb.w	ip, [r3, #4]
20024d82:	0212      	lsls	r2, r2, #8
20024d84:	f402 6270 	and.w	r2, r2, #3840	@ 0xf00
20024d88:	ea4c 0c02 	orr.w	ip, ip, r2
20024d8c:	f8a1 c000 	strh.w	ip, [r1]
20024d90:	799d      	ldrb	r5, [r3, #6]
20024d92:	795a      	ldrb	r2, [r3, #5]
20024d94:	012d      	lsls	r5, r5, #4
20024d96:	f005 0510 	and.w	r5, r5, #16
20024d9a:	ea45 1512 	orr.w	r5, r5, r2, lsr #4
20024d9e:	808d      	strh	r5, [r1, #4]
20024da0:	79df      	ldrb	r7, [r3, #7]
20024da2:	799a      	ldrb	r2, [r3, #6]
20024da4:	01ff      	lsls	r7, r7, #7
20024da6:	f407 6778 	and.w	r7, r7, #3968	@ 0xf80
20024daa:	ea47 0752 	orr.w	r7, r7, r2, lsr #1
20024dae:	804f      	strh	r7, [r1, #2]
20024db0:	7a1c      	ldrb	r4, [r3, #8]
20024db2:	79da      	ldrb	r2, [r3, #7]
20024db4:	00e4      	lsls	r4, r4, #3
20024db6:	f004 0418 	and.w	r4, r4, #24
20024dba:	ea44 1452 	orr.w	r4, r4, r2, lsr #5
20024dbe:	80cc      	strh	r4, [r1, #6]
20024dc0:	7a5a      	ldrb	r2, [r3, #9]
20024dc2:	7a1e      	ldrb	r6, [r3, #8]
20024dc4:	0192      	lsls	r2, r2, #6
20024dc6:	f402 627c 	and.w	r2, r2, #4032	@ 0xfc0
20024dca:	ea42 0296 	orr.w	r2, r2, r6, lsr #2
20024dce:	810a      	strh	r2, [r1, #8]
20024dd0:	7a9e      	ldrb	r6, [r3, #10]
20024dd2:	7a5b      	ldrb	r3, [r3, #9]
20024dd4:	00b6      	lsls	r6, r6, #2
20024dd6:	f006 063c 	and.w	r6, r6, #60	@ 0x3c
20024dda:	ea46 1393 	orr.w	r3, r6, r3, lsr #6
20024dde:	eb05 0585 	add.w	r5, r5, r5, lsl #2
20024de2:	eb04 0484 	add.w	r4, r4, r4, lsl #2
20024de6:	eb03 0383 	add.w	r3, r3, r3, lsl #2
20024dea:	eb05 0585 	add.w	r5, r5, r5, lsl #2
20024dee:	eb04 0484 	add.w	r4, r4, r4, lsl #2
20024df2:	eb03 0383 	add.w	r3, r3, r3, lsl #2
20024df6:	00ad      	lsls	r5, r5, #2
20024df8:	00a4      	lsls	r4, r4, #2
20024dfa:	009b      	lsls	r3, r3, #2
20024dfc:	808d      	strh	r5, [r1, #4]
20024dfe:	80cc      	strh	r4, [r1, #6]
20024e00:	814b      	strh	r3, [r1, #10]
20024e02:	f1bc 0f00 	cmp.w	ip, #0
20024e06:	d0af      	beq.n	20024d68 <BSP_CONFIG_get+0xc>
20024e08:	2d00      	cmp	r5, #0
20024e0a:	d0ad      	beq.n	20024d68 <BSP_CONFIG_get+0xc>
20024e0c:	2f00      	cmp	r7, #0
20024e0e:	d0ab      	beq.n	20024d68 <BSP_CONFIG_get+0xc>
20024e10:	2c00      	cmp	r4, #0
20024e12:	d0a9      	beq.n	20024d68 <BSP_CONFIG_get+0xc>
20024e14:	2a00      	cmp	r2, #0
20024e16:	d0a7      	beq.n	20024d68 <BSP_CONFIG_get+0xc>
20024e18:	2b00      	cmp	r3, #0
20024e1a:	d0a5      	beq.n	20024d68 <BSP_CONFIG_get+0xc>
20024e1c:	e7a5      	b.n	20024d6a <BSP_CONFIG_get+0xe>
20024e1e:	2c06      	cmp	r4, #6
20024e20:	d132      	bne.n	20024e88 <BSP_CONFIG_get+0x12c>
20024e22:	280e      	cmp	r0, #14
20024e24:	dda0      	ble.n	20024d68 <BSP_CONFIG_get+0xc>
20024e26:	f002 0207 	and.w	r2, r2, #7
20024e2a:	700a      	strb	r2, [r1, #0]
20024e2c:	781a      	ldrb	r2, [r3, #0]
20024e2e:	f3c2 04c0 	ubfx	r4, r2, #3, #1
20024e32:	704c      	strb	r4, [r1, #1]
20024e34:	785c      	ldrb	r4, [r3, #1]
20024e36:	0912      	lsrs	r2, r2, #4
20024e38:	f004 050f 	and.w	r5, r4, #15
20024e3c:	0924      	lsrs	r4, r4, #4
20024e3e:	708a      	strb	r2, [r1, #2]
20024e40:	70cd      	strb	r5, [r1, #3]
20024e42:	710c      	strb	r4, [r1, #4]
20024e44:	7b5c      	ldrb	r4, [r3, #13]
20024e46:	789e      	ldrb	r6, [r3, #2]
20024e48:	0924      	lsrs	r4, r4, #4
20024e4a:	730c      	strb	r4, [r1, #12]
20024e4c:	7b9d      	ldrb	r5, [r3, #14]
20024e4e:	f005 050f 	and.w	r5, r5, #15
20024e52:	734d      	strb	r5, [r1, #13]
20024e54:	0935      	lsrs	r5, r6, #4
20024e56:	718d      	strb	r5, [r1, #6]
20024e58:	78dd      	ldrb	r5, [r3, #3]
20024e5a:	f006 060f 	and.w	r6, r6, #15
20024e5e:	f005 070f 	and.w	r7, r5, #15
20024e62:	71cf      	strb	r7, [r1, #7]
20024e64:	7b5f      	ldrb	r7, [r3, #13]
20024e66:	092d      	lsrs	r5, r5, #4
20024e68:	f007 0707 	and.w	r7, r7, #7
20024e6c:	720f      	strb	r7, [r1, #8]
20024e6e:	7b5b      	ldrb	r3, [r3, #13]
20024e70:	738d      	strb	r5, [r1, #14]
20024e72:	f3c3 03c0 	ubfx	r3, r3, #3, #1
20024e76:	724b      	strb	r3, [r1, #9]
20024e78:	714e      	strb	r6, [r1, #5]
20024e7a:	2a00      	cmp	r2, #0
20024e7c:	f43f af74 	beq.w	20024d68 <BSP_CONFIG_get+0xc>
20024e80:	2c00      	cmp	r4, #0
20024e82:	f43f af71 	beq.w	20024d68 <BSP_CONFIG_get+0xc>
20024e86:	e770      	b.n	20024d6a <BSP_CONFIG_get+0xe>
20024e88:	2c15      	cmp	r4, #21
20024e8a:	f47f af6d 	bne.w	20024d68 <BSP_CONFIG_get+0xc>
20024e8e:	2807      	cmp	r0, #7
20024e90:	f77f af6a 	ble.w	20024d68 <BSP_CONFIG_get+0xc>
20024e94:	7a9a      	ldrb	r2, [r3, #10]
20024e96:	0912      	lsrs	r2, r2, #4
20024e98:	700a      	strb	r2, [r1, #0]
20024e9a:	7ada      	ldrb	r2, [r3, #11]
20024e9c:	f002 023f 	and.w	r2, r2, #63	@ 0x3f
20024ea0:	704a      	strb	r2, [r1, #1]
20024ea2:	7b1a      	ldrb	r2, [r3, #12]
20024ea4:	7adc      	ldrb	r4, [r3, #11]
20024ea6:	0092      	lsls	r2, r2, #2
20024ea8:	f002 021c 	and.w	r2, r2, #28
20024eac:	ea42 1294 	orr.w	r2, r2, r4, lsr #6
20024eb0:	708a      	strb	r2, [r1, #2]
20024eb2:	7b1a      	ldrb	r2, [r3, #12]
20024eb4:	08d2      	lsrs	r2, r2, #3
20024eb6:	70ca      	strb	r2, [r1, #3]
20024eb8:	7b9a      	ldrb	r2, [r3, #14]
20024eba:	7bdb      	ldrb	r3, [r3, #15]
20024ebc:	011b      	lsls	r3, r3, #4
20024ebe:	ea43 1312 	orr.w	r3, r3, r2, lsr #4
20024ec2:	710b      	strb	r3, [r1, #4]
20024ec4:	e751      	b.n	20024d6a <BSP_CONFIG_get+0xe>
20024ec6:	bf00      	nop
20024ec8:	2004ccac 	.word	0x2004ccac

20024ecc <spi_nor_get_ext_cfg_by_id>:
20024ecc:	2000      	movs	r0, #0
20024ece:	4770      	bx	lr

20024ed0 <spi_nor_get_user_flash_cfg>:
20024ed0:	2000      	movs	r0, #0
20024ed2:	4770      	bx	lr

20024ed4 <spi_flash_get_rdid>:
20024ed4:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20024ed6:	4604      	mov	r4, r0
20024ed8:	3801      	subs	r0, #1
20024eda:	b2c0      	uxtb	r0, r0
20024edc:	28fd      	cmp	r0, #253	@ 0xfd
20024ede:	d816      	bhi.n	20024f0e <spi_flash_get_rdid+0x3a>
20024ee0:	2500      	movs	r5, #0
20024ee2:	4e0d      	ldr	r6, [pc, #52]	@ (20024f18 <spi_flash_get_rdid+0x44>)
20024ee4:	f856 0b04 	ldr.w	r0, [r6], #4
20024ee8:	7807      	ldrb	r7, [r0, #0]
20024eea:	b937      	cbnz	r7, 20024efa <spi_flash_get_rdid+0x26>
20024eec:	3501      	adds	r5, #1
20024eee:	2d06      	cmp	r5, #6
20024ef0:	d1f8      	bne.n	20024ee4 <spi_flash_get_rdid+0x10>
20024ef2:	4620      	mov	r0, r4
20024ef4:	f7ff ffec 	bl	20024ed0 <spi_nor_get_user_flash_cfg>
20024ef8:	e00d      	b.n	20024f16 <spi_flash_get_rdid+0x42>
20024efa:	42a7      	cmp	r7, r4
20024efc:	d105      	bne.n	20024f0a <spi_flash_get_rdid+0x36>
20024efe:	7847      	ldrb	r7, [r0, #1]
20024f00:	4297      	cmp	r7, r2
20024f02:	d102      	bne.n	20024f0a <spi_flash_get_rdid+0x36>
20024f04:	7887      	ldrb	r7, [r0, #2]
20024f06:	428f      	cmp	r7, r1
20024f08:	d003      	beq.n	20024f12 <spi_flash_get_rdid+0x3e>
20024f0a:	3008      	adds	r0, #8
20024f0c:	e7ec      	b.n	20024ee8 <spi_flash_get_rdid+0x14>
20024f0e:	2000      	movs	r0, #0
20024f10:	e001      	b.n	20024f16 <spi_flash_get_rdid+0x42>
20024f12:	b103      	cbz	r3, 20024f16 <spi_flash_get_rdid+0x42>
20024f14:	701d      	strb	r5, [r3, #0]
20024f16:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20024f18:	20042c1c 	.word	0x20042c1c

20024f1c <spi_flash_get_cmd_by_id>:
20024f1c:	b507      	push	{r0, r1, r2, lr}
20024f1e:	f10d 0307 	add.w	r3, sp, #7
20024f22:	f7ff ffd7 	bl	20024ed4 <spi_flash_get_rdid>
20024f26:	4b06      	ldr	r3, [pc, #24]	@ (20024f40 <spi_flash_get_cmd_by_id+0x24>)
20024f28:	b140      	cbz	r0, 20024f3c <spi_flash_get_cmd_by_id+0x20>
20024f2a:	f44f 7105 	mov.w	r1, #532	@ 0x214
20024f2e:	f89d 2007 	ldrb.w	r2, [sp, #7]
20024f32:	fb01 3002 	mla	r0, r1, r2, r3
20024f36:	b003      	add	sp, #12
20024f38:	f85d fb04 	ldr.w	pc, [sp], #4
20024f3c:	4618      	mov	r0, r3
20024f3e:	e7fa      	b.n	20024f36 <spi_flash_get_cmd_by_id+0x1a>
20024f40:	20042e64 	.word	0x20042e64

20024f44 <spi_flash_get_size_by_id>:
20024f44:	b508      	push	{r3, lr}
20024f46:	2300      	movs	r3, #0
20024f48:	f7ff ffc4 	bl	20024ed4 <spi_flash_get_rdid>
20024f4c:	b108      	cbz	r0, 20024f52 <spi_flash_get_size_by_id+0xe>
20024f4e:	6840      	ldr	r0, [r0, #4]
20024f50:	bd08      	pop	{r3, pc}
20024f52:	f44f 2000 	mov.w	r0, #524288	@ 0x80000
20024f56:	e7fb      	b.n	20024f50 <spi_flash_get_size_by_id+0xc>

20024f58 <spi_flash_is_support_dtr>:
20024f58:	b508      	push	{r3, lr}
20024f5a:	2300      	movs	r3, #0
20024f5c:	f7ff ffba 	bl	20024ed4 <spi_flash_get_rdid>
20024f60:	b110      	cbz	r0, 20024f68 <spi_flash_is_support_dtr+0x10>
20024f62:	78c0      	ldrb	r0, [r0, #3]
20024f64:	f000 0001 	and.w	r0, r0, #1
20024f68:	bd08      	pop	{r3, pc}
	...

20024f6c <spi_flash_get_otp_base>:
20024f6c:	b508      	push	{r3, lr}
20024f6e:	2300      	movs	r3, #0
20024f70:	f7ff ffb0 	bl	20024ed4 <spi_flash_get_rdid>
20024f74:	b130      	cbz	r0, 20024f84 <spi_flash_get_otp_base+0x18>
20024f76:	78c3      	ldrb	r3, [r0, #3]
20024f78:	4803      	ldr	r0, [pc, #12]	@ (20024f88 <spi_flash_get_otp_base+0x1c>)
20024f7a:	f003 0306 	and.w	r3, r3, #6
20024f7e:	2b02      	cmp	r3, #2
20024f80:	bf18      	it	ne
20024f82:	2000      	movne	r0, #0
20024f84:	bd08      	pop	{r3, pc}
20024f86:	bf00      	nop
20024f88:	00ffc000 	.word	0x00ffc000

20024f8c <spi_nand_get_user_flash_cfg>:
20024f8c:	2000      	movs	r0, #0
20024f8e:	4770      	bx	lr

20024f90 <spi_nand_get_rdid>:
20024f90:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20024f92:	4604      	mov	r4, r0
20024f94:	3801      	subs	r0, #1
20024f96:	b2c0      	uxtb	r0, r0
20024f98:	28fd      	cmp	r0, #253	@ 0xfd
20024f9a:	d816      	bhi.n	20024fca <spi_nand_get_rdid+0x3a>
20024f9c:	2500      	movs	r5, #0
20024f9e:	4e0d      	ldr	r6, [pc, #52]	@ (20024fd4 <spi_nand_get_rdid+0x44>)
20024fa0:	f856 0b04 	ldr.w	r0, [r6], #4
20024fa4:	7807      	ldrb	r7, [r0, #0]
20024fa6:	b937      	cbnz	r7, 20024fb6 <spi_nand_get_rdid+0x26>
20024fa8:	3501      	adds	r5, #1
20024faa:	2d06      	cmp	r5, #6
20024fac:	d1f8      	bne.n	20024fa0 <spi_nand_get_rdid+0x10>
20024fae:	4620      	mov	r0, r4
20024fb0:	f7ff ffec 	bl	20024f8c <spi_nand_get_user_flash_cfg>
20024fb4:	e00d      	b.n	20024fd2 <spi_nand_get_rdid+0x42>
20024fb6:	42a7      	cmp	r7, r4
20024fb8:	d105      	bne.n	20024fc6 <spi_nand_get_rdid+0x36>
20024fba:	7847      	ldrb	r7, [r0, #1]
20024fbc:	4297      	cmp	r7, r2
20024fbe:	d102      	bne.n	20024fc6 <spi_nand_get_rdid+0x36>
20024fc0:	7887      	ldrb	r7, [r0, #2]
20024fc2:	428f      	cmp	r7, r1
20024fc4:	d003      	beq.n	20024fce <spi_nand_get_rdid+0x3e>
20024fc6:	3008      	adds	r0, #8
20024fc8:	e7ec      	b.n	20024fa4 <spi_nand_get_rdid+0x14>
20024fca:	2000      	movs	r0, #0
20024fcc:	e001      	b.n	20024fd2 <spi_nand_get_rdid+0x42>
20024fce:	b103      	cbz	r3, 20024fd2 <spi_nand_get_rdid+0x42>
20024fd0:	701d      	strb	r5, [r3, #0]
20024fd2:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20024fd4:	20043adc 	.word	0x20043adc

20024fd8 <spi_nand_get_cmd_by_id>:
20024fd8:	b507      	push	{r0, r1, r2, lr}
20024fda:	f10d 0307 	add.w	r3, sp, #7
20024fde:	f7ff ffd7 	bl	20024f90 <spi_nand_get_rdid>
20024fe2:	b130      	cbz	r0, 20024ff2 <spi_nand_get_cmd_by_id+0x1a>
20024fe4:	f44f 7205 	mov.w	r2, #532	@ 0x214
20024fe8:	f89d 3007 	ldrb.w	r3, [sp, #7]
20024fec:	4802      	ldr	r0, [pc, #8]	@ (20024ff8 <spi_nand_get_cmd_by_id+0x20>)
20024fee:	fb02 0003 	mla	r0, r2, r3, r0
20024ff2:	b003      	add	sp, #12
20024ff4:	f85d fb04 	ldr.w	pc, [sp], #4
20024ff8:	20043d24 	.word	0x20043d24

20024ffc <spi_nand_get_ext_cfg_by_id>:
20024ffc:	2000      	movs	r0, #0
20024ffe:	4770      	bx	lr

20025000 <HAL_GET_NAND_FLASH_DEFAUT_IDX>:
20025000:	f04f 30ff 	mov.w	r0, #4294967295
20025004:	4770      	bx	lr
	...

20025008 <spi_nand_get_default_ctable>:
20025008:	b508      	push	{r3, lr}
2002500a:	f7ff fff9 	bl	20025000 <HAL_GET_NAND_FLASH_DEFAUT_IDX>
2002500e:	1e03      	subs	r3, r0, #0
20025010:	bfa5      	ittet	ge
20025012:	f44f 7205 	movge.w	r2, #532	@ 0x214
20025016:	4802      	ldrge	r0, [pc, #8]	@ (20025020 <spi_nand_get_default_ctable+0x18>)
20025018:	2000      	movlt	r0, #0
2002501a:	fb02 0003 	mlage	r0, r2, r3, r0
2002501e:	bd08      	pop	{r3, pc}
20025020:	20043d24 	.word	0x20043d24

20025024 <spi_nand_get_size_by_id>:
20025024:	b508      	push	{r3, lr}
20025026:	2300      	movs	r3, #0
20025028:	f7ff ffb2 	bl	20024f90 <spi_nand_get_rdid>
2002502c:	b108      	cbz	r0, 20025032 <spi_nand_get_size_by_id+0xe>
2002502e:	6840      	ldr	r0, [r0, #4]
20025030:	bd08      	pop	{r3, pc}
20025032:	f04f 6080 	mov.w	r0, #67108864	@ 0x4000000
20025036:	e7fb      	b.n	20025030 <spi_nand_get_size_by_id+0xc>

20025038 <spi_nand_get_plane_select_flag>:
20025038:	b508      	push	{r3, lr}
2002503a:	2300      	movs	r3, #0
2002503c:	f7ff ffa8 	bl	20024f90 <spi_nand_get_rdid>
20025040:	b110      	cbz	r0, 20025048 <spi_nand_get_plane_select_flag+0x10>
20025042:	78c0      	ldrb	r0, [r0, #3]
20025044:	f3c0 0040 	ubfx	r0, r0, #1, #1
20025048:	bd08      	pop	{r3, pc}

2002504a <spi_nand_get_big_page_flag>:
2002504a:	b508      	push	{r3, lr}
2002504c:	2300      	movs	r3, #0
2002504e:	f7ff ff9f 	bl	20024f90 <spi_nand_get_rdid>
20025052:	b110      	cbz	r0, 2002505a <spi_nand_get_big_page_flag+0x10>
20025054:	78c0      	ldrb	r0, [r0, #3]
20025056:	f3c0 0081 	ubfx	r0, r0, #2, #2
2002505a:	bd08      	pop	{r3, pc}

2002505c <spi_nand_get_ecc_mode>:
2002505c:	b508      	push	{r3, lr}
2002505e:	2300      	movs	r3, #0
20025060:	f7ff ff96 	bl	20024f90 <spi_nand_get_rdid>
20025064:	b108      	cbz	r0, 2002506a <spi_nand_get_ecc_mode+0xe>
20025066:	78c0      	ldrb	r0, [r0, #3]
20025068:	0900      	lsrs	r0, r0, #4
2002506a:	bd08      	pop	{r3, pc}

2002506c <bbm_map_check.part.0>:
2002506c:	b5f7      	push	{r0, r1, r2, r4, r5, r6, r7, lr}
2002506e:	4b21      	ldr	r3, [pc, #132]	@ (200250f4 <bbm_map_check.part.0+0x88>)
20025070:	4606      	mov	r6, r0
20025072:	681d      	ldr	r5, [r3, #0]
20025074:	4b20      	ldr	r3, [pc, #128]	@ (200250f8 <bbm_map_check.part.0+0x8c>)
20025076:	3d04      	subs	r5, #4
20025078:	681f      	ldr	r7, [r3, #0]
2002507a:	2300      	movs	r3, #0
2002507c:	f100 0e1a 	add.w	lr, r0, #26
20025080:	42ab      	cmp	r3, r5
20025082:	db02      	blt.n	2002508a <bbm_map_check.part.0+0x1e>
20025084:	2000      	movs	r0, #0
20025086:	b003      	add	sp, #12
20025088:	bdf0      	pop	{r4, r5, r6, r7, pc}
2002508a:	8b31      	ldrh	r1, [r6, #24]
2002508c:	b321      	cbz	r1, 200250d8 <bbm_map_check.part.0+0x6c>
2002508e:	8b72      	ldrh	r2, [r6, #26]
20025090:	b33a      	cbz	r2, 200250e2 <bbm_map_check.part.0+0x76>
20025092:	42b9      	cmp	r1, r7
20025094:	d201      	bcs.n	2002509a <bbm_map_check.part.0+0x2e>
20025096:	4297      	cmp	r7, r2
20025098:	d905      	bls.n	200250a6 <bbm_map_check.part.0+0x3a>
2002509a:	4b18      	ldr	r3, [pc, #96]	@ (200250fc <bbm_map_check.part.0+0x90>)
2002509c:	681b      	ldr	r3, [r3, #0]
2002509e:	b10b      	cbz	r3, 200250a4 <bbm_map_check.part.0+0x38>
200250a0:	4817      	ldr	r0, [pc, #92]	@ (20025100 <bbm_map_check.part.0+0x94>)
200250a2:	4798      	blx	r3
200250a4:	e7fe      	b.n	200250a4 <bbm_map_check.part.0+0x38>
200250a6:	3301      	adds	r3, #1
200250a8:	461c      	mov	r4, r3
200250aa:	42ac      	cmp	r4, r5
200250ac:	db01      	blt.n	200250b2 <bbm_map_check.part.0+0x46>
200250ae:	3604      	adds	r6, #4
200250b0:	e7e6      	b.n	20025080 <bbm_map_check.part.0+0x14>
200250b2:	f83e c024 	ldrh.w	ip, [lr, r4, lsl #2]
200250b6:	f1bc 0f00 	cmp.w	ip, #0
200250ba:	d0f8      	beq.n	200250ae <bbm_map_check.part.0+0x42>
200250bc:	4562      	cmp	r2, ip
200250be:	d109      	bne.n	200250d4 <bbm_map_check.part.0+0x68>
200250c0:	4b0e      	ldr	r3, [pc, #56]	@ (200250fc <bbm_map_check.part.0+0x90>)
200250c2:	681d      	ldr	r5, [r3, #0]
200250c4:	b12d      	cbz	r5, 200250d2 <bbm_map_check.part.0+0x66>
200250c6:	3406      	adds	r4, #6
200250c8:	f830 3024 	ldrh.w	r3, [r0, r4, lsl #2]
200250cc:	480d      	ldr	r0, [pc, #52]	@ (20025104 <bbm_map_check.part.0+0x98>)
200250ce:	9200      	str	r2, [sp, #0]
200250d0:	47a8      	blx	r5
200250d2:	e7fe      	b.n	200250d2 <bbm_map_check.part.0+0x66>
200250d4:	3401      	adds	r4, #1
200250d6:	e7e8      	b.n	200250aa <bbm_map_check.part.0+0x3e>
200250d8:	eb00 0283 	add.w	r2, r0, r3, lsl #2
200250dc:	8b52      	ldrh	r2, [r2, #26]
200250de:	2a00      	cmp	r2, #0
200250e0:	d0d0      	beq.n	20025084 <bbm_map_check.part.0+0x18>
200250e2:	4a06      	ldr	r2, [pc, #24]	@ (200250fc <bbm_map_check.part.0+0x90>)
200250e4:	6814      	ldr	r4, [r2, #0]
200250e6:	b124      	cbz	r4, 200250f2 <bbm_map_check.part.0+0x86>
200250e8:	eb00 0383 	add.w	r3, r0, r3, lsl #2
200250ec:	8b5a      	ldrh	r2, [r3, #26]
200250ee:	4806      	ldr	r0, [pc, #24]	@ (20025108 <bbm_map_check.part.0+0x9c>)
200250f0:	47a0      	blx	r4
200250f2:	e7fe      	b.n	200250f2 <bbm_map_check.part.0+0x86>
200250f4:	2004ccdc 	.word	0x2004ccdc
200250f8:	2004cce0 	.word	0x2004cce0
200250fc:	2004cccc 	.word	0x2004cccc
20025100:	20026d2d 	.word	0x20026d2d
20025104:	20026d4a 	.word	0x20026d4a
20025108:	20026d97 	.word	0x20026d97

2002510c <bbm_crc_check>:
2002510c:	f04f 32ff 	mov.w	r2, #4294967295
20025110:	b510      	push	{r4, lr}
20025112:	4c07      	ldr	r4, [pc, #28]	@ (20025130 <bbm_crc_check+0x24>)
20025114:	4401      	add	r1, r0
20025116:	4288      	cmp	r0, r1
20025118:	d101      	bne.n	2002511e <bbm_crc_check+0x12>
2002511a:	43d0      	mvns	r0, r2
2002511c:	bd10      	pop	{r4, pc}
2002511e:	f810 3b01 	ldrb.w	r3, [r0], #1
20025122:	4053      	eors	r3, r2
20025124:	b2db      	uxtb	r3, r3
20025126:	f854 3023 	ldr.w	r3, [r4, r3, lsl #2]
2002512a:	ea83 2212 	eor.w	r2, r3, r2, lsr #8
2002512e:	e7f2      	b.n	20025116 <bbm_crc_check+0xa>
20025130:	20027858 	.word	0x20027858

20025134 <bbm_get_phy_blk>:
20025134:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20025136:	4b14      	ldr	r3, [pc, #80]	@ (20025188 <bbm_get_phy_blk+0x54>)
20025138:	4601      	mov	r1, r0
2002513a:	681e      	ldr	r6, [r3, #0]
2002513c:	42b0      	cmp	r0, r6
2002513e:	d21e      	bcs.n	2002517e <bbm_get_phy_blk+0x4a>
20025140:	b138      	cbz	r0, 20025152 <bbm_get_phy_blk+0x1e>
20025142:	4b12      	ldr	r3, [pc, #72]	@ (2002518c <bbm_get_phy_blk+0x58>)
20025144:	2200      	movs	r2, #0
20025146:	681c      	ldr	r4, [r3, #0]
20025148:	4b11      	ldr	r3, [pc, #68]	@ (20025190 <bbm_get_phy_blk+0x5c>)
2002514a:	3c04      	subs	r4, #4
2002514c:	461d      	mov	r5, r3
2002514e:	4294      	cmp	r4, r2
20025150:	dc00      	bgt.n	20025154 <bbm_get_phy_blk+0x20>
20025152:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20025154:	8b1f      	ldrh	r7, [r3, #24]
20025156:	428f      	cmp	r7, r1
20025158:	d10a      	bne.n	20025170 <bbm_get_phy_blk+0x3c>
2002515a:	eb05 0582 	add.w	r5, r5, r2, lsl #2
2002515e:	8b6a      	ldrh	r2, [r5, #26]
20025160:	4296      	cmp	r6, r2
20025162:	dd0f      	ble.n	20025184 <bbm_get_phy_blk+0x50>
20025164:	4b0b      	ldr	r3, [pc, #44]	@ (20025194 <bbm_get_phy_blk+0x60>)
20025166:	681b      	ldr	r3, [r3, #0]
20025168:	b10b      	cbz	r3, 2002516e <bbm_get_phy_blk+0x3a>
2002516a:	480b      	ldr	r0, [pc, #44]	@ (20025198 <bbm_get_phy_blk+0x64>)
2002516c:	4798      	blx	r3
2002516e:	e7fe      	b.n	2002516e <bbm_get_phy_blk+0x3a>
20025170:	b917      	cbnz	r7, 20025178 <bbm_get_phy_blk+0x44>
20025172:	8b5f      	ldrh	r7, [r3, #26]
20025174:	2f00      	cmp	r7, #0
20025176:	d0ec      	beq.n	20025152 <bbm_get_phy_blk+0x1e>
20025178:	3201      	adds	r2, #1
2002517a:	3304      	adds	r3, #4
2002517c:	e7e7      	b.n	2002514e <bbm_get_phy_blk+0x1a>
2002517e:	f04f 30ff 	mov.w	r0, #4294967295
20025182:	e7e6      	b.n	20025152 <bbm_get_phy_blk+0x1e>
20025184:	4610      	mov	r0, r2
20025186:	e7e4      	b.n	20025152 <bbm_get_phy_blk+0x1e>
20025188:	2004cce0 	.word	0x2004cce0
2002518c:	2004ccdc 	.word	0x2004ccdc
20025190:	2004cce4 	.word	0x2004cce4
20025194:	2004cccc 	.word	0x2004cccc
20025198:	20026db5 	.word	0x20026db5

2002519c <bbm_get_version_inblk>:
2002519c:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
200251a0:	4607      	mov	r7, r0
200251a2:	4688      	mov	r8, r1
200251a4:	b087      	sub	sp, #28
200251a6:	2900      	cmp	r1, #0
200251a8:	d14b      	bne.n	20025242 <bbm_get_version_inblk+0xa6>
200251aa:	2500      	movs	r5, #0
200251ac:	4628      	mov	r0, r5
200251ae:	b007      	add	sp, #28
200251b0:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
200251b4:	2200      	movs	r2, #0
200251b6:	e9cd 2201 	strd	r2, r2, [sp, #4]
200251ba:	4e26      	ldr	r6, [pc, #152]	@ (20025254 <bbm_get_version_inblk+0xb8>)
200251bc:	9100      	str	r1, [sp, #0]
200251be:	4638      	mov	r0, r7
200251c0:	4621      	mov	r1, r4
200251c2:	6833      	ldr	r3, [r6, #0]
200251c4:	f7fb fb06 	bl	200207d4 <port_read_page>
200251c8:	2800      	cmp	r0, #0
200251ca:	dd32      	ble.n	20025232 <bbm_get_version_inblk+0x96>
200251cc:	6832      	ldr	r2, [r6, #0]
200251ce:	6813      	ldr	r3, [r2, #0]
200251d0:	455b      	cmp	r3, fp
200251d2:	d123      	bne.n	2002521c <bbm_get_version_inblk+0x80>
200251d4:	6856      	ldr	r6, [r2, #4]
200251d6:	f3c6 061e 	ubfx	r6, r6, #0, #31
200251da:	42ae      	cmp	r6, r5
200251dc:	dd15      	ble.n	2002520a <bbm_get_version_inblk+0x6e>
200251de:	4610      	mov	r0, r2
200251e0:	2110      	movs	r1, #16
200251e2:	9205      	str	r2, [sp, #20]
200251e4:	f7ff ff92 	bl	2002510c <bbm_crc_check>
200251e8:	9a05      	ldr	r2, [sp, #20]
200251ea:	6913      	ldr	r3, [r2, #16]
200251ec:	4283      	cmp	r3, r0
200251ee:	d113      	bne.n	20025218 <bbm_get_version_inblk+0x7c>
200251f0:	f8c8 4000 	str.w	r4, [r8]
200251f4:	4635      	mov	r5, r6
200251f6:	3401      	adds	r4, #1
200251f8:	f8da 1000 	ldr.w	r1, [sl]
200251fc:	f8d9 3000 	ldr.w	r3, [r9]
20025200:	fbb3 f3f1 	udiv	r3, r3, r1
20025204:	42a3      	cmp	r3, r4
20025206:	d8d5      	bhi.n	200251b4 <bbm_get_version_inblk+0x18>
20025208:	e7d0      	b.n	200251ac <bbm_get_version_inblk+0x10>
2002520a:	4b13      	ldr	r3, [pc, #76]	@ (20025258 <bbm_get_version_inblk+0xbc>)
2002520c:	681b      	ldr	r3, [r3, #0]
2002520e:	b11b      	cbz	r3, 20025218 <bbm_get_version_inblk+0x7c>
20025210:	4632      	mov	r2, r6
20025212:	4629      	mov	r1, r5
20025214:	4811      	ldr	r0, [pc, #68]	@ (2002525c <bbm_get_version_inblk+0xc0>)
20025216:	4798      	blx	r3
20025218:	462e      	mov	r6, r5
2002521a:	e7eb      	b.n	200251f4 <bbm_get_version_inblk+0x58>
2002521c:	1c5a      	adds	r2, r3, #1
2002521e:	d0c5      	beq.n	200251ac <bbm_get_version_inblk+0x10>
20025220:	4a0d      	ldr	r2, [pc, #52]	@ (20025258 <bbm_get_version_inblk+0xbc>)
20025222:	6815      	ldr	r5, [r2, #0]
20025224:	2d00      	cmp	r5, #0
20025226:	d0c0      	beq.n	200251aa <bbm_get_version_inblk+0xe>
20025228:	4622      	mov	r2, r4
2002522a:	4639      	mov	r1, r7
2002522c:	480c      	ldr	r0, [pc, #48]	@ (20025260 <bbm_get_version_inblk+0xc4>)
2002522e:	47a8      	blx	r5
20025230:	e7bb      	b.n	200251aa <bbm_get_version_inblk+0xe>
20025232:	4b09      	ldr	r3, [pc, #36]	@ (20025258 <bbm_get_version_inblk+0xbc>)
20025234:	681b      	ldr	r3, [r3, #0]
20025236:	2b00      	cmp	r3, #0
20025238:	d0ee      	beq.n	20025218 <bbm_get_version_inblk+0x7c>
2002523a:	4622      	mov	r2, r4
2002523c:	4639      	mov	r1, r7
2002523e:	4809      	ldr	r0, [pc, #36]	@ (20025264 <bbm_get_version_inblk+0xc8>)
20025240:	e7e9      	b.n	20025216 <bbm_get_version_inblk+0x7a>
20025242:	2400      	movs	r4, #0
20025244:	f8df a020 	ldr.w	sl, [pc, #32]	@ 20025268 <bbm_get_version_inblk+0xcc>
20025248:	4625      	mov	r5, r4
2002524a:	f8df 9020 	ldr.w	r9, [pc, #32]	@ 2002526c <bbm_get_version_inblk+0xd0>
2002524e:	f8df b020 	ldr.w	fp, [pc, #32]	@ 20025270 <bbm_get_version_inblk+0xd4>
20025252:	e7d1      	b.n	200251f8 <bbm_get_version_inblk+0x5c>
20025254:	2004ccd0 	.word	0x2004ccd0
20025258:	2004cccc 	.word	0x2004cccc
2002525c:	20026dd4 	.word	0x20026dd4
20025260:	20026e01 	.word	0x20026e01
20025264:	20026e32 	.word	0x20026e32
20025268:	2004499c 	.word	0x2004499c
2002526c:	200449a0 	.word	0x200449a0
20025270:	5366424d 	.word	0x5366424d

20025274 <bbm_get_map_table>:
20025274:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20025278:	2801      	cmp	r0, #1
2002527a:	4607      	mov	r7, r0
2002527c:	f8df b15c 	ldr.w	fp, [pc, #348]	@ 200253dc <bbm_get_map_table+0x168>
20025280:	b087      	sub	sp, #28
20025282:	dd0a      	ble.n	2002529a <bbm_get_map_table+0x26>
20025284:	f8db 3000 	ldr.w	r3, [fp]
20025288:	b91b      	cbnz	r3, 20025292 <bbm_get_map_table+0x1e>
2002528a:	2000      	movs	r0, #0
2002528c:	b007      	add	sp, #28
2002528e:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
20025292:	4601      	mov	r1, r0
20025294:	4847      	ldr	r0, [pc, #284]	@ (200253b4 <bbm_get_map_table+0x140>)
20025296:	4798      	blx	r3
20025298:	e7f7      	b.n	2002528a <bbm_get_map_table+0x16>
2002529a:	f8df 8144 	ldr.w	r8, [pc, #324]	@ 200253e0 <bbm_get_map_table+0x16c>
2002529e:	2800      	cmp	r0, #0
200252a0:	d163      	bne.n	2002536a <bbm_get_map_table+0xf6>
200252a2:	f8b8 6000 	ldrh.w	r6, [r8]
200252a6:	f8b8 5002 	ldrh.w	r5, [r8, #2]
200252aa:	2e00      	cmp	r6, #0
200252ac:	d062      	beq.n	20025374 <bbm_get_map_table+0x100>
200252ae:	4630      	mov	r0, r6
200252b0:	a904      	add	r1, sp, #16
200252b2:	f7ff ff73 	bl	2002519c <bbm_get_version_inblk>
200252b6:	4681      	mov	r9, r0
200252b8:	2d00      	cmp	r5, #0
200252ba:	d05d      	beq.n	20025378 <bbm_get_map_table+0x104>
200252bc:	4628      	mov	r0, r5
200252be:	a905      	add	r1, sp, #20
200252c0:	f7ff ff6c 	bl	2002519c <bbm_get_version_inblk>
200252c4:	4604      	mov	r4, r0
200252c6:	f8db a000 	ldr.w	sl, [fp]
200252ca:	f1ba 0f00 	cmp.w	sl, #0
200252ce:	d005      	beq.n	200252dc <bbm_get_map_table+0x68>
200252d0:	4623      	mov	r3, r4
200252d2:	4632      	mov	r2, r6
200252d4:	4649      	mov	r1, r9
200252d6:	4838      	ldr	r0, [pc, #224]	@ (200253b8 <bbm_get_map_table+0x144>)
200252d8:	9500      	str	r5, [sp, #0]
200252da:	47d0      	blx	sl
200252dc:	45a1      	cmp	r9, r4
200252de:	d0d4      	beq.n	2002528a <bbm_get_map_table+0x16>
200252e0:	f04f 0200 	mov.w	r2, #0
200252e4:	bf98      	it	ls
200252e6:	462e      	movls	r6, r5
200252e8:	f107 0308 	add.w	r3, r7, #8
200252ec:	bf94      	ite	ls
200252ee:	f828 5013 	strhls.w	r5, [r8, r3, lsl #1]
200252f2:	f828 6013 	strhhi.w	r6, [r8, r3, lsl #1]
200252f6:	e9cd 2201 	strd	r2, r2, [sp, #4]
200252fa:	4b30      	ldr	r3, [pc, #192]	@ (200253bc <bbm_get_map_table+0x148>)
200252fc:	bf88      	it	hi
200252fe:	f8dd a010 	ldrhi.w	sl, [sp, #16]
20025302:	681b      	ldr	r3, [r3, #0]
20025304:	bf98      	it	ls
20025306:	f8dd a014 	ldrls.w	sl, [sp, #20]
2002530a:	f8df 80d8 	ldr.w	r8, [pc, #216]	@ 200253e4 <bbm_get_map_table+0x170>
2002530e:	9300      	str	r3, [sp, #0]
20025310:	4651      	mov	r1, sl
20025312:	4630      	mov	r0, r6
20025314:	f8d8 3000 	ldr.w	r3, [r8]
20025318:	bf88      	it	hi
2002531a:	464c      	movhi	r4, r9
2002531c:	f7fb fa5a 	bl	200207d4 <port_read_page>
20025320:	2800      	cmp	r0, #0
20025322:	f8db 5000 	ldr.w	r5, [fp]
20025326:	dd38      	ble.n	2002539a <bbm_get_map_table+0x126>
20025328:	f8d8 8000 	ldr.w	r8, [r8]
2002532c:	4b24      	ldr	r3, [pc, #144]	@ (200253c0 <bbm_get_map_table+0x14c>)
2002532e:	f8d8 2000 	ldr.w	r2, [r8]
20025332:	429a      	cmp	r2, r3
20025334:	d12b      	bne.n	2002538e <bbm_get_map_table+0x11a>
20025336:	2110      	movs	r1, #16
20025338:	4640      	mov	r0, r8
2002533a:	f7ff fee7 	bl	2002510c <bbm_crc_check>
2002533e:	f8d8 2010 	ldr.w	r2, [r8, #16]
20025342:	4601      	mov	r1, r0
20025344:	4282      	cmp	r2, r0
20025346:	d11e      	bne.n	20025386 <bbm_get_map_table+0x112>
20025348:	f8d8 1004 	ldr.w	r1, [r8, #4]
2002534c:	f3c1 011e 	ubfx	r1, r1, #0, #31
20025350:	42a1      	cmp	r1, r4
20025352:	d113      	bne.n	2002537c <bbm_get_map_table+0x108>
20025354:	f44f 7202 	mov.w	r2, #520	@ 0x208
20025358:	481a      	ldr	r0, [pc, #104]	@ (200253c4 <bbm_get_map_table+0x150>)
2002535a:	4641      	mov	r1, r8
2002535c:	fb02 0007 	mla	r0, r2, r7, r0
20025360:	f001 f867 	bl	20026432 <memcpy>
20025364:	bb0d      	cbnz	r5, 200253aa <bbm_get_map_table+0x136>
20025366:	4620      	mov	r0, r4
20025368:	e790      	b.n	2002528c <bbm_get_map_table+0x18>
2002536a:	f8b8 6004 	ldrh.w	r6, [r8, #4]
2002536e:	f8b8 5006 	ldrh.w	r5, [r8, #6]
20025372:	e79a      	b.n	200252aa <bbm_get_map_table+0x36>
20025374:	46b1      	mov	r9, r6
20025376:	e79f      	b.n	200252b8 <bbm_get_map_table+0x44>
20025378:	462c      	mov	r4, r5
2002537a:	e7a4      	b.n	200252c6 <bbm_get_map_table+0x52>
2002537c:	b115      	cbz	r5, 20025384 <bbm_get_map_table+0x110>
2002537e:	4622      	mov	r2, r4
20025380:	4811      	ldr	r0, [pc, #68]	@ (200253c8 <bbm_get_map_table+0x154>)
20025382:	47a8      	blx	r5
20025384:	e7fe      	b.n	20025384 <bbm_get_map_table+0x110>
20025386:	b10d      	cbz	r5, 2002538c <bbm_get_map_table+0x118>
20025388:	4810      	ldr	r0, [pc, #64]	@ (200253cc <bbm_get_map_table+0x158>)
2002538a:	47a8      	blx	r5
2002538c:	e7fe      	b.n	2002538c <bbm_get_map_table+0x118>
2002538e:	b11d      	cbz	r5, 20025398 <bbm_get_map_table+0x124>
20025390:	4652      	mov	r2, sl
20025392:	4631      	mov	r1, r6
20025394:	480e      	ldr	r0, [pc, #56]	@ (200253d0 <bbm_get_map_table+0x15c>)
20025396:	47a8      	blx	r5
20025398:	e7fe      	b.n	20025398 <bbm_get_map_table+0x124>
2002539a:	2d00      	cmp	r5, #0
2002539c:	f43f af75 	beq.w	2002528a <bbm_get_map_table+0x16>
200253a0:	4652      	mov	r2, sl
200253a2:	4631      	mov	r1, r6
200253a4:	480b      	ldr	r0, [pc, #44]	@ (200253d4 <bbm_get_map_table+0x160>)
200253a6:	47a8      	blx	r5
200253a8:	e76f      	b.n	2002528a <bbm_get_map_table+0x16>
200253aa:	4621      	mov	r1, r4
200253ac:	480a      	ldr	r0, [pc, #40]	@ (200253d8 <bbm_get_map_table+0x164>)
200253ae:	47a8      	blx	r5
200253b0:	e7d9      	b.n	20025366 <bbm_get_map_table+0xf2>
200253b2:	bf00      	nop
200253b4:	20026e50 	.word	0x20026e50
200253b8:	20026e64 	.word	0x20026e64
200253bc:	2004499c 	.word	0x2004499c
200253c0:	5366424d 	.word	0x5366424d
200253c4:	2004cce4 	.word	0x2004cce4
200253c8:	20026e8a 	.word	0x20026e8a
200253cc:	20026ed4 	.word	0x20026ed4
200253d0:	20026ee6 	.word	0x20026ee6
200253d4:	20026f1b 	.word	0x20026f1b
200253d8:	20026f47 	.word	0x20026f47
200253dc:	2004cccc 	.word	0x2004cccc
200253e0:	2004d0f4 	.word	0x2004d0f4
200253e4:	2004ccd0 	.word	0x2004ccd0

200253e8 <bbm_get_page_num>:
200253e8:	e92d 43f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, lr}
200253ec:	4605      	mov	r5, r0
200253ee:	2400      	movs	r4, #0
200253f0:	4f13      	ldr	r7, [pc, #76]	@ (20025440 <bbm_get_page_num+0x58>)
200253f2:	4e14      	ldr	r6, [pc, #80]	@ (20025444 <bbm_get_page_num+0x5c>)
200253f4:	f8df 8050 	ldr.w	r8, [pc, #80]	@ 20025448 <bbm_get_page_num+0x60>
200253f8:	b085      	sub	sp, #20
200253fa:	6839      	ldr	r1, [r7, #0]
200253fc:	6833      	ldr	r3, [r6, #0]
200253fe:	fbb3 f3f1 	udiv	r3, r3, r1
20025402:	42a3      	cmp	r3, r4
20025404:	d802      	bhi.n	2002540c <bbm_get_page_num+0x24>
20025406:	f04f 34ff 	mov.w	r4, #4294967295
2002540a:	e015      	b.n	20025438 <bbm_get_page_num+0x50>
2002540c:	2200      	movs	r2, #0
2002540e:	e9cd 2201 	strd	r2, r2, [sp, #4]
20025412:	f8df 9038 	ldr.w	r9, [pc, #56]	@ 2002544c <bbm_get_page_num+0x64>
20025416:	9100      	str	r1, [sp, #0]
20025418:	4628      	mov	r0, r5
2002541a:	4621      	mov	r1, r4
2002541c:	f8d9 3000 	ldr.w	r3, [r9]
20025420:	f7fb f9d8 	bl	200207d4 <port_read_page>
20025424:	b120      	cbz	r0, 20025430 <bbm_get_page_num+0x48>
20025426:	f8d9 3000 	ldr.w	r3, [r9]
2002542a:	681b      	ldr	r3, [r3, #0]
2002542c:	4543      	cmp	r3, r8
2002542e:	d101      	bne.n	20025434 <bbm_get_page_num+0x4c>
20025430:	3401      	adds	r4, #1
20025432:	e7e2      	b.n	200253fa <bbm_get_page_num+0x12>
20025434:	3301      	adds	r3, #1
20025436:	d1fb      	bne.n	20025430 <bbm_get_page_num+0x48>
20025438:	4620      	mov	r0, r4
2002543a:	b005      	add	sp, #20
2002543c:	e8bd 83f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, pc}
20025440:	2004499c 	.word	0x2004499c
20025444:	200449a0 	.word	0x200449a0
20025448:	5366424d 	.word	0x5366424d
2002544c:	2004ccd0 	.word	0x2004ccd0

20025450 <bbm_read_page>:
20025450:	b5f0      	push	{r4, r5, r6, r7, lr}
20025452:	4604      	mov	r4, r0
20025454:	b085      	sub	sp, #20
20025456:	b280      	uxth	r0, r0
20025458:	461f      	mov	r7, r3
2002545a:	460d      	mov	r5, r1
2002545c:	4616      	mov	r6, r2
2002545e:	f7ff fe69 	bl	20025134 <bbm_get_phy_blk>
20025462:	1c43      	adds	r3, r0, #1
20025464:	d108      	bne.n	20025478 <bbm_read_page+0x28>
20025466:	4b0a      	ldr	r3, [pc, #40]	@ (20025490 <bbm_read_page+0x40>)
20025468:	681b      	ldr	r3, [r3, #0]
2002546a:	b113      	cbz	r3, 20025472 <bbm_read_page+0x22>
2002546c:	4621      	mov	r1, r4
2002546e:	4809      	ldr	r0, [pc, #36]	@ (20025494 <bbm_read_page+0x44>)
20025470:	4798      	blx	r3
20025472:	2000      	movs	r0, #0
20025474:	b005      	add	sp, #20
20025476:	bdf0      	pop	{r4, r5, r6, r7, pc}
20025478:	9b0c      	ldr	r3, [sp, #48]	@ 0x30
2002547a:	4632      	mov	r2, r6
2002547c:	9302      	str	r3, [sp, #8]
2002547e:	9b0b      	ldr	r3, [sp, #44]	@ 0x2c
20025480:	4629      	mov	r1, r5
20025482:	9301      	str	r3, [sp, #4]
20025484:	9b0a      	ldr	r3, [sp, #40]	@ 0x28
20025486:	9300      	str	r3, [sp, #0]
20025488:	463b      	mov	r3, r7
2002548a:	f7fb f9a3 	bl	200207d4 <port_read_page>
2002548e:	e7f1      	b.n	20025474 <bbm_read_page+0x24>
20025490:	2004cccc 	.word	0x2004cccc
20025494:	20026f5a 	.word	0x20026f5a

20025498 <port_write_page>:
20025498:	4b01      	ldr	r3, [pc, #4]	@ (200254a0 <port_write_page+0x8>)
2002549a:	6818      	ldr	r0, [r3, #0]
2002549c:	4770      	bx	lr
2002549e:	bf00      	nop
200254a0:	2004499c 	.word	0x2004499c

200254a4 <bbm_write_talbe.isra.0>:
200254a4:	b5f7      	push	{r0, r1, r2, r4, r5, r6, r7, lr}
200254a6:	4604      	mov	r4, r0
200254a8:	4608      	mov	r0, r1
200254aa:	460e      	mov	r6, r1
200254ac:	f7ff ff9c 	bl	200253e8 <bbm_get_page_num>
200254b0:	1e05      	subs	r5, r0, #0
200254b2:	db25      	blt.n	20025500 <bbm_write_talbe.isra.0+0x5c>
200254b4:	4b13      	ldr	r3, [pc, #76]	@ (20025504 <bbm_write_talbe.isra.0+0x60>)
200254b6:	681a      	ldr	r2, [r3, #0]
200254b8:	4b13      	ldr	r3, [pc, #76]	@ (20025508 <bbm_write_talbe.isra.0+0x64>)
200254ba:	681b      	ldr	r3, [r3, #0]
200254bc:	fbb3 f3f2 	udiv	r3, r3, r2
200254c0:	429d      	cmp	r5, r3
200254c2:	da1d      	bge.n	20025500 <bbm_write_talbe.isra.0+0x5c>
200254c4:	4f11      	ldr	r7, [pc, #68]	@ (2002550c <bbm_write_talbe.isra.0+0x68>)
200254c6:	21ff      	movs	r1, #255	@ 0xff
200254c8:	6838      	ldr	r0, [r7, #0]
200254ca:	f000 ff43 	bl	20026354 <memset>
200254ce:	4264      	negs	r4, r4
200254d0:	490f      	ldr	r1, [pc, #60]	@ (20025510 <bbm_write_talbe.isra.0+0x6c>)
200254d2:	f404 7402 	and.w	r4, r4, #520	@ 0x208
200254d6:	f44f 7202 	mov.w	r2, #520	@ 0x208
200254da:	6838      	ldr	r0, [r7, #0]
200254dc:	4421      	add	r1, r4
200254de:	f000 ffa8 	bl	20026432 <memcpy>
200254e2:	6838      	ldr	r0, [r7, #0]
200254e4:	b160      	cbz	r0, 20025500 <bbm_write_talbe.isra.0+0x5c>
200254e6:	6802      	ldr	r2, [r0, #0]
200254e8:	4b0a      	ldr	r3, [pc, #40]	@ (20025514 <bbm_write_talbe.isra.0+0x70>)
200254ea:	429a      	cmp	r2, r3
200254ec:	d108      	bne.n	20025500 <bbm_write_talbe.isra.0+0x5c>
200254ee:	f7ff fdbd 	bl	2002506c <bbm_map_check.part.0>
200254f2:	2300      	movs	r3, #0
200254f4:	9300      	str	r3, [sp, #0]
200254f6:	4629      	mov	r1, r5
200254f8:	4630      	mov	r0, r6
200254fa:	683a      	ldr	r2, [r7, #0]
200254fc:	f7ff ffcc 	bl	20025498 <port_write_page>
20025500:	b003      	add	sp, #12
20025502:	bdf0      	pop	{r4, r5, r6, r7, pc}
20025504:	2004499c 	.word	0x2004499c
20025508:	200449a0 	.word	0x200449a0
2002550c:	2004ccd0 	.word	0x2004ccd0
20025510:	2004cce4 	.word	0x2004cce4
20025514:	5366424d 	.word	0x5366424d

20025518 <port_erase_block>:
20025518:	2000      	movs	r0, #0
2002551a:	4770      	bx	lr

2002551c <bbm_init_table>:
2002551c:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20025520:	4c7c      	ldr	r4, [pc, #496]	@ (20025714 <bbm_init_table+0x1f8>)
20025522:	4b7d      	ldr	r3, [pc, #500]	@ (20025718 <bbm_init_table+0x1fc>)
20025524:	6822      	ldr	r2, [r4, #0]
20025526:	b085      	sub	sp, #20
20025528:	429a      	cmp	r2, r3
2002552a:	f000 80ed 	beq.w	20025708 <bbm_init_table+0x1ec>
2002552e:	f8d4 2208 	ldr.w	r2, [r4, #520]	@ 0x208
20025532:	429a      	cmp	r2, r3
20025534:	f000 80e8 	beq.w	20025708 <bbm_init_table+0x1ec>
20025538:	6023      	str	r3, [r4, #0]
2002553a:	2301      	movs	r3, #1
2002553c:	6063      	str	r3, [r4, #4]
2002553e:	2300      	movs	r3, #0
20025540:	f8df 9208 	ldr.w	r9, [pc, #520]	@ 2002574c <bbm_init_table+0x230>
20025544:	8123      	strh	r3, [r4, #8]
20025546:	f8d9 3000 	ldr.w	r3, [r9]
2002554a:	f8df 8204 	ldr.w	r8, [pc, #516]	@ 20025750 <bbm_init_table+0x234>
2002554e:	3b04      	subs	r3, #4
20025550:	f8df a200 	ldr.w	sl, [pc, #512]	@ 20025754 <bbm_init_table+0x238>
20025554:	8163      	strh	r3, [r4, #10]
20025556:	f8d8 3000 	ldr.w	r3, [r8]
2002555a:	f8da 5000 	ldr.w	r5, [sl]
2002555e:	3b01      	subs	r3, #1
20025560:	4e6e      	ldr	r6, [pc, #440]	@ (2002571c <bbm_init_table+0x200>)
20025562:	81a3      	strh	r3, [r4, #12]
20025564:	81e5      	strh	r5, [r4, #14]
20025566:	f8d8 3000 	ldr.w	r3, [r8]
2002556a:	429d      	cmp	r5, r3
2002556c:	db10      	blt.n	20025590 <bbm_init_table+0x74>
2002556e:	2500      	movs	r5, #0
20025570:	462f      	mov	r7, r5
20025572:	f8df b1a8 	ldr.w	fp, [pc, #424]	@ 2002571c <bbm_init_table+0x200>
20025576:	f8da 6000 	ldr.w	r6, [sl]
2002557a:	42b5      	cmp	r5, r6
2002557c:	db1d      	blt.n	200255ba <bbm_init_table+0x9e>
2002557e:	8963      	ldrh	r3, [r4, #10]
20025580:	2b00      	cmp	r3, #0
20025582:	d148      	bne.n	20025616 <bbm_init_table+0xfa>
20025584:	4b65      	ldr	r3, [pc, #404]	@ (2002571c <bbm_init_table+0x200>)
20025586:	681b      	ldr	r3, [r3, #0]
20025588:	b10b      	cbz	r3, 2002558e <bbm_init_table+0x72>
2002558a:	4865      	ldr	r0, [pc, #404]	@ (20025720 <bbm_init_table+0x204>)
2002558c:	4798      	blx	r3
2002558e:	e7fe      	b.n	2002558e <bbm_init_table+0x72>
20025590:	4628      	mov	r0, r5
20025592:	f7fb f985 	bl	200208a0 <bbm_get_bb>
20025596:	b950      	cbnz	r0, 200255ae <bbm_init_table+0x92>
20025598:	4628      	mov	r0, r5
2002559a:	f7ff ffbd 	bl	20025518 <port_erase_block>
2002559e:	b120      	cbz	r0, 200255aa <bbm_init_table+0x8e>
200255a0:	6833      	ldr	r3, [r6, #0]
200255a2:	b113      	cbz	r3, 200255aa <bbm_init_table+0x8e>
200255a4:	4629      	mov	r1, r5
200255a6:	485f      	ldr	r0, [pc, #380]	@ (20025724 <bbm_init_table+0x208>)
200255a8:	4798      	blx	r3
200255aa:	3501      	adds	r5, #1
200255ac:	e7db      	b.n	20025566 <bbm_init_table+0x4a>
200255ae:	6833      	ldr	r3, [r6, #0]
200255b0:	2b00      	cmp	r3, #0
200255b2:	d0fa      	beq.n	200255aa <bbm_init_table+0x8e>
200255b4:	4629      	mov	r1, r5
200255b6:	485c      	ldr	r0, [pc, #368]	@ (20025728 <bbm_init_table+0x20c>)
200255b8:	e7f6      	b.n	200255a8 <bbm_init_table+0x8c>
200255ba:	4628      	mov	r0, r5
200255bc:	f7fb f970 	bl	200208a0 <bbm_get_bb>
200255c0:	b338      	cbz	r0, 20025612 <bbm_init_table+0xf6>
200255c2:	f8db 3000 	ldr.w	r3, [fp]
200255c6:	b113      	cbz	r3, 200255ce <bbm_init_table+0xb2>
200255c8:	4629      	mov	r1, r5
200255ca:	4858      	ldr	r0, [pc, #352]	@ (2002572c <bbm_init_table+0x210>)
200255cc:	4798      	blx	r3
200255ce:	89a0      	ldrh	r0, [r4, #12]
200255d0:	f7fb f966 	bl	200208a0 <bbm_get_bb>
200255d4:	89a3      	ldrh	r3, [r4, #12]
200255d6:	4606      	mov	r6, r0
200255d8:	3b01      	subs	r3, #1
200255da:	81a3      	strh	r3, [r4, #12]
200255dc:	8963      	ldrh	r3, [r4, #10]
200255de:	3b01      	subs	r3, #1
200255e0:	b29b      	uxth	r3, r3
200255e2:	8163      	strh	r3, [r4, #10]
200255e4:	b108      	cbz	r0, 200255ea <bbm_init_table+0xce>
200255e6:	2b00      	cmp	r3, #0
200255e8:	d1f1      	bne.n	200255ce <bbm_init_table+0xb2>
200255ea:	f8db 3000 	ldr.w	r3, [fp]
200255ee:	b11b      	cbz	r3, 200255f8 <bbm_init_table+0xdc>
200255f0:	463a      	mov	r2, r7
200255f2:	4629      	mov	r1, r5
200255f4:	484e      	ldr	r0, [pc, #312]	@ (20025730 <bbm_init_table+0x214>)
200255f6:	4798      	blx	r3
200255f8:	b93e      	cbnz	r6, 2002560a <bbm_init_table+0xee>
200255fa:	89a2      	ldrh	r2, [r4, #12]
200255fc:	1dbb      	adds	r3, r7, #6
200255fe:	f824 5023 	strh.w	r5, [r4, r3, lsl #2]
20025602:	3201      	adds	r2, #1
20025604:	eb04 0383 	add.w	r3, r4, r3, lsl #2
20025608:	805a      	strh	r2, [r3, #2]
2002560a:	8923      	ldrh	r3, [r4, #8]
2002560c:	3701      	adds	r7, #1
2002560e:	3301      	adds	r3, #1
20025610:	8123      	strh	r3, [r4, #8]
20025612:	3501      	adds	r5, #1
20025614:	e7af      	b.n	20025576 <bbm_init_table+0x5a>
20025616:	2110      	movs	r1, #16
20025618:	483e      	ldr	r0, [pc, #248]	@ (20025714 <bbm_init_table+0x1f8>)
2002561a:	f7ff fd77 	bl	2002510c <bbm_crc_check>
2002561e:	f8d9 1000 	ldr.w	r1, [r9]
20025622:	6120      	str	r0, [r4, #16]
20025624:	3904      	subs	r1, #4
20025626:	0089      	lsls	r1, r1, #2
20025628:	4842      	ldr	r0, [pc, #264]	@ (20025734 <bbm_init_table+0x218>)
2002562a:	f7ff fd6f 	bl	2002510c <bbm_crc_check>
2002562e:	f44f 7202 	mov.w	r2, #520	@ 0x208
20025632:	4938      	ldr	r1, [pc, #224]	@ (20025714 <bbm_init_table+0x1f8>)
20025634:	6160      	str	r0, [r4, #20]
20025636:	1888      	adds	r0, r1, r2
20025638:	f000 fefb 	bl	20026432 <memcpy>
2002563c:	f894 320f 	ldrb.w	r3, [r4, #527]	@ 0x20f
20025640:	2110      	movs	r1, #16
20025642:	f043 0380 	orr.w	r3, r3, #128	@ 0x80
20025646:	483c      	ldr	r0, [pc, #240]	@ (20025738 <bbm_init_table+0x21c>)
20025648:	f884 320f 	strb.w	r3, [r4, #527]	@ 0x20f
2002564c:	f7ff fd5e 	bl	2002510c <bbm_crc_check>
20025650:	2700      	movs	r7, #0
20025652:	f8df a104 	ldr.w	sl, [pc, #260]	@ 20025758 <bbm_init_table+0x23c>
20025656:	f8df 9104 	ldr.w	r9, [pc, #260]	@ 2002575c <bbm_init_table+0x240>
2002565a:	f8c4 0218 	str.w	r0, [r4, #536]	@ 0x218
2002565e:	f8d8 3000 	ldr.w	r3, [r8]
20025662:	429e      	cmp	r6, r3
20025664:	db08      	blt.n	20025678 <bbm_init_table+0x15c>
20025666:	2f03      	cmp	r7, #3
20025668:	dc2f      	bgt.n	200256ca <bbm_init_table+0x1ae>
2002566a:	4b2c      	ldr	r3, [pc, #176]	@ (2002571c <bbm_init_table+0x200>)
2002566c:	681b      	ldr	r3, [r3, #0]
2002566e:	b113      	cbz	r3, 20025676 <bbm_init_table+0x15a>
20025670:	4639      	mov	r1, r7
20025672:	4832      	ldr	r0, [pc, #200]	@ (2002573c <bbm_init_table+0x220>)
20025674:	4798      	blx	r3
20025676:	e7fe      	b.n	20025676 <bbm_init_table+0x15a>
20025678:	4630      	mov	r0, r6
2002567a:	f7fb f911 	bl	200208a0 <bbm_get_bb>
2002567e:	4604      	mov	r4, r0
20025680:	bb08      	cbnz	r0, 200256c6 <bbm_init_table+0x1aa>
20025682:	f8da 5000 	ldr.w	r5, [sl]
20025686:	21ff      	movs	r1, #255	@ 0xff
20025688:	462a      	mov	r2, r5
2002568a:	f8d9 0000 	ldr.w	r0, [r9]
2002568e:	f000 fe61 	bl	20026354 <memset>
20025692:	e9cd 4401 	strd	r4, r4, [sp, #4]
20025696:	9500      	str	r5, [sp, #0]
20025698:	f8d9 3000 	ldr.w	r3, [r9]
2002569c:	4622      	mov	r2, r4
2002569e:	4621      	mov	r1, r4
200256a0:	4630      	mov	r0, r6
200256a2:	f7fb f897 	bl	200207d4 <port_read_page>
200256a6:	f8da 3000 	ldr.w	r3, [sl]
200256aa:	4298      	cmp	r0, r3
200256ac:	d109      	bne.n	200256c2 <bbm_init_table+0x1a6>
200256ae:	f8d9 3000 	ldr.w	r3, [r9]
200256b2:	681b      	ldr	r3, [r3, #0]
200256b4:	3301      	adds	r3, #1
200256b6:	bf01      	itttt	eq
200256b8:	4b21      	ldreq	r3, [pc, #132]	@ (20025740 <bbm_init_table+0x224>)
200256ba:	1d3a      	addeq	r2, r7, #4
200256bc:	f823 6012 	strheq.w	r6, [r3, r2, lsl #1]
200256c0:	3701      	addeq	r7, #1
200256c2:	2f03      	cmp	r7, #3
200256c4:	dc01      	bgt.n	200256ca <bbm_init_table+0x1ae>
200256c6:	3601      	adds	r6, #1
200256c8:	e7c9      	b.n	2002565e <bbm_init_table+0x142>
200256ca:	2500      	movs	r5, #0
200256cc:	4c1c      	ldr	r4, [pc, #112]	@ (20025740 <bbm_init_table+0x224>)
200256ce:	2000      	movs	r0, #0
200256d0:	8921      	ldrh	r1, [r4, #8]
200256d2:	f7ff fee7 	bl	200254a4 <bbm_write_talbe.isra.0>
200256d6:	8923      	ldrh	r3, [r4, #8]
200256d8:	2001      	movs	r0, #1
200256da:	8961      	ldrh	r1, [r4, #10]
200256dc:	8023      	strh	r3, [r4, #0]
200256de:	8223      	strh	r3, [r4, #16]
200256e0:	8125      	strh	r5, [r4, #8]
200256e2:	f7ff fedf 	bl	200254a4 <bbm_write_talbe.isra.0>
200256e6:	8963      	ldrh	r3, [r4, #10]
200256e8:	8165      	strh	r5, [r4, #10]
200256ea:	80a3      	strh	r3, [r4, #4]
200256ec:	8263      	strh	r3, [r4, #18]
200256ee:	89a3      	ldrh	r3, [r4, #12]
200256f0:	8063      	strh	r3, [r4, #2]
200256f2:	89e3      	ldrh	r3, [r4, #14]
200256f4:	80e3      	strh	r3, [r4, #6]
200256f6:	4b09      	ldr	r3, [pc, #36]	@ (2002571c <bbm_init_table+0x200>)
200256f8:	681b      	ldr	r3, [r3, #0]
200256fa:	b10b      	cbz	r3, 20025700 <bbm_init_table+0x1e4>
200256fc:	4811      	ldr	r0, [pc, #68]	@ (20025744 <bbm_init_table+0x228>)
200256fe:	4798      	blx	r3
20025700:	2000      	movs	r0, #0
20025702:	b005      	add	sp, #20
20025704:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
20025708:	4b04      	ldr	r3, [pc, #16]	@ (2002571c <bbm_init_table+0x200>)
2002570a:	681b      	ldr	r3, [r3, #0]
2002570c:	b10b      	cbz	r3, 20025712 <bbm_init_table+0x1f6>
2002570e:	480e      	ldr	r0, [pc, #56]	@ (20025748 <bbm_init_table+0x22c>)
20025710:	4798      	blx	r3
20025712:	e7fe      	b.n	20025712 <bbm_init_table+0x1f6>
20025714:	2004cce4 	.word	0x2004cce4
20025718:	5366424d 	.word	0x5366424d
2002571c:	2004cccc 	.word	0x2004cccc
20025720:	20026fef 	.word	0x20026fef
20025724:	20026f7d 	.word	0x20026f7d
20025728:	20026f9f 	.word	0x20026f9f
2002572c:	20026fbc 	.word	0x20026fbc
20025730:	20026fdb 	.word	0x20026fdb
20025734:	2004ccfc 	.word	0x2004ccfc
20025738:	2004ceec 	.word	0x2004ceec
2002573c:	20027009 	.word	0x20027009
20025740:	2004d0f4 	.word	0x2004d0f4
20025744:	20027030 	.word	0x20027030
20025748:	2002704c 	.word	0x2002704c
2002574c:	2004ccdc 	.word	0x2004ccdc
20025750:	2004ccd8 	.word	0x2004ccd8
20025754:	2004cce0 	.word	0x2004cce0
20025758:	2004499c 	.word	0x2004499c
2002575c:	2004ccd0 	.word	0x2004ccd0

20025760 <sif_bbm_init>:
20025760:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20025764:	b087      	sub	sp, #28
20025766:	2900      	cmp	r1, #0
20025768:	f000 8129 	beq.w	200259be <sif_bbm_init+0x25e>
2002576c:	4b95      	ldr	r3, [pc, #596]	@ (200259c4 <sif_bbm_init+0x264>)
2002576e:	681a      	ldr	r2, [r3, #0]
20025770:	2a01      	cmp	r2, #1
20025772:	d108      	bne.n	20025786 <sif_bbm_init+0x26>
20025774:	4b94      	ldr	r3, [pc, #592]	@ (200259c8 <sif_bbm_init+0x268>)
20025776:	681b      	ldr	r3, [r3, #0]
20025778:	b10b      	cbz	r3, 2002577e <sif_bbm_init+0x1e>
2002577a:	4894      	ldr	r0, [pc, #592]	@ (200259cc <sif_bbm_init+0x26c>)
2002577c:	4798      	blx	r3
2002577e:	2000      	movs	r0, #0
20025780:	b007      	add	sp, #28
20025782:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
20025786:	2201      	movs	r2, #1
20025788:	601a      	str	r2, [r3, #0]
2002578a:	4b91      	ldr	r3, [pc, #580]	@ (200259d0 <sif_bbm_init+0x270>)
2002578c:	681c      	ldr	r4, [r3, #0]
2002578e:	b904      	cbnz	r4, 20025792 <sif_bbm_init+0x32>
20025790:	e7fe      	b.n	20025790 <sif_bbm_init+0x30>
20025792:	f8df a27c 	ldr.w	sl, [pc, #636]	@ 20025a10 <sif_bbm_init+0x2b0>
20025796:	f8da 2000 	ldr.w	r2, [sl]
2002579a:	b902      	cbnz	r2, 2002579e <sif_bbm_init+0x3e>
2002579c:	e7fe      	b.n	2002579c <sif_bbm_init+0x3c>
2002579e:	fbb0 f4f4 	udiv	r4, r0, r4
200257a2:	f04f 0800 	mov.w	r8, #0
200257a6:	4a8b      	ldr	r2, [pc, #556]	@ (200259d4 <sif_bbm_init+0x274>)
200257a8:	f8df b268 	ldr.w	fp, [pc, #616]	@ 20025a14 <sif_bbm_init+0x2b4>
200257ac:	0963      	lsrs	r3, r4, #5
200257ae:	f8df 9268 	ldr.w	r9, [pc, #616]	@ 20025a18 <sif_bbm_init+0x2b8>
200257b2:	6013      	str	r3, [r2, #0]
200257b4:	f8cb 4000 	str.w	r4, [fp]
200257b8:	1ae4      	subs	r4, r4, r3
200257ba:	4b87      	ldr	r3, [pc, #540]	@ (200259d8 <sif_bbm_init+0x278>)
200257bc:	2218      	movs	r2, #24
200257be:	f8c9 1000 	str.w	r1, [r9]
200257c2:	4886      	ldr	r0, [pc, #536]	@ (200259dc <sif_bbm_init+0x27c>)
200257c4:	2100      	movs	r1, #0
200257c6:	601c      	str	r4, [r3, #0]
200257c8:	f000 fdc4 	bl	20026354 <memset>
200257cc:	f44f 6282 	mov.w	r2, #1040	@ 0x410
200257d0:	2100      	movs	r1, #0
200257d2:	4883      	ldr	r0, [pc, #524]	@ (200259e0 <sif_bbm_init+0x280>)
200257d4:	f000 fdbe 	bl	20026354 <memset>
200257d8:	4647      	mov	r7, r8
200257da:	4646      	mov	r6, r8
200257dc:	f8db 3000 	ldr.w	r3, [fp]
200257e0:	429c      	cmp	r4, r3
200257e2:	db02      	blt.n	200257ea <sif_bbm_init+0x8a>
200257e4:	f04f 35ff 	mov.w	r5, #4294967295
200257e8:	e064      	b.n	200258b4 <sif_bbm_init+0x154>
200257ea:	4620      	mov	r0, r4
200257ec:	f7fb f858 	bl	200208a0 <bbm_get_bb>
200257f0:	4605      	mov	r5, r0
200257f2:	b138      	cbz	r0, 20025804 <sif_bbm_init+0xa4>
200257f4:	4b74      	ldr	r3, [pc, #464]	@ (200259c8 <sif_bbm_init+0x268>)
200257f6:	681b      	ldr	r3, [r3, #0]
200257f8:	b113      	cbz	r3, 20025800 <sif_bbm_init+0xa0>
200257fa:	4621      	mov	r1, r4
200257fc:	4879      	ldr	r0, [pc, #484]	@ (200259e4 <sif_bbm_init+0x284>)
200257fe:	4798      	blx	r3
20025800:	3401      	adds	r4, #1
20025802:	e7eb      	b.n	200257dc <sif_bbm_init+0x7c>
20025804:	f8da 2000 	ldr.w	r2, [sl]
20025808:	21ff      	movs	r1, #255	@ 0xff
2002580a:	f8d9 0000 	ldr.w	r0, [r9]
2002580e:	9205      	str	r2, [sp, #20]
20025810:	f000 fda0 	bl	20026354 <memset>
20025814:	9a05      	ldr	r2, [sp, #20]
20025816:	e9cd 5501 	strd	r5, r5, [sp, #4]
2002581a:	9200      	str	r2, [sp, #0]
2002581c:	f8d9 3000 	ldr.w	r3, [r9]
20025820:	462a      	mov	r2, r5
20025822:	4629      	mov	r1, r5
20025824:	4620      	mov	r0, r4
20025826:	f7fa ffd5 	bl	200207d4 <port_read_page>
2002582a:	f8da 3000 	ldr.w	r3, [sl]
2002582e:	4298      	cmp	r0, r3
20025830:	d12e      	bne.n	20025890 <sif_bbm_init+0x130>
20025832:	f8d9 1000 	ldr.w	r1, [r9]
20025836:	486c      	ldr	r0, [pc, #432]	@ (200259e8 <sif_bbm_init+0x288>)
20025838:	680b      	ldr	r3, [r1, #0]
2002583a:	b2a2      	uxth	r2, r4
2002583c:	4283      	cmp	r3, r0
2002583e:	4b67      	ldr	r3, [pc, #412]	@ (200259dc <sif_bbm_init+0x27c>)
20025840:	d11f      	bne.n	20025882 <sif_bbm_init+0x122>
20025842:	f991 1007 	ldrsb.w	r1, [r1, #7]
20025846:	2900      	cmp	r1, #0
20025848:	bfb5      	itete	lt
2002584a:	eb03 0147 	addlt.w	r1, r3, r7, lsl #1
2002584e:	f823 2016 	strhge.w	r2, [r3, r6, lsl #1]
20025852:	808a      	strhlt	r2, [r1, #4]
20025854:	3601      	addge	r6, #1
20025856:	bfb8      	it	lt
20025858:	3701      	addlt	r7, #1
2002585a:	eb06 0208 	add.w	r2, r6, r8
2002585e:	443a      	add	r2, r7
20025860:	2a03      	cmp	r2, #3
20025862:	ddcd      	ble.n	20025800 <sif_bbm_init+0xa0>
20025864:	2e00      	cmp	r6, #0
20025866:	f000 8081 	beq.w	2002596c <sif_bbm_init+0x20c>
2002586a:	2f00      	cmp	r7, #0
2002586c:	d07e      	beq.n	2002596c <sif_bbm_init+0x20c>
2002586e:	2e01      	cmp	r6, #1
20025870:	d001      	beq.n	20025876 <sif_bbm_init+0x116>
20025872:	2f01      	cmp	r7, #1
20025874:	d11e      	bne.n	200258b4 <sif_bbm_init+0x154>
20025876:	8819      	ldrh	r1, [r3, #0]
20025878:	891a      	ldrh	r2, [r3, #8]
2002587a:	b981      	cbnz	r1, 2002589e <sif_bbm_init+0x13e>
2002587c:	801a      	strh	r2, [r3, #0]
2002587e:	895a      	ldrh	r2, [r3, #10]
20025880:	e013      	b.n	200258aa <sif_bbm_init+0x14a>
20025882:	f108 0104 	add.w	r1, r8, #4
20025886:	f823 2011 	strh.w	r2, [r3, r1, lsl #1]
2002588a:	f108 0801 	add.w	r8, r8, #1
2002588e:	e7e4      	b.n	2002585a <sif_bbm_init+0xfa>
20025890:	4b4d      	ldr	r3, [pc, #308]	@ (200259c8 <sif_bbm_init+0x268>)
20025892:	681b      	ldr	r3, [r3, #0]
20025894:	2b00      	cmp	r3, #0
20025896:	d0b3      	beq.n	20025800 <sif_bbm_init+0xa0>
20025898:	4854      	ldr	r0, [pc, #336]	@ (200259ec <sif_bbm_init+0x28c>)
2002589a:	1c61      	adds	r1, r4, #1
2002589c:	e7af      	b.n	200257fe <sif_bbm_init+0x9e>
2002589e:	8859      	ldrh	r1, [r3, #2]
200258a0:	b909      	cbnz	r1, 200258a6 <sif_bbm_init+0x146>
200258a2:	805a      	strh	r2, [r3, #2]
200258a4:	e7eb      	b.n	2002587e <sif_bbm_init+0x11e>
200258a6:	2a00      	cmp	r2, #0
200258a8:	d0e9      	beq.n	2002587e <sif_bbm_init+0x11e>
200258aa:	8899      	ldrh	r1, [r3, #4]
200258ac:	2900      	cmp	r1, #0
200258ae:	d158      	bne.n	20025962 <sif_bbm_init+0x202>
200258b0:	809a      	strh	r2, [r3, #4]
200258b2:	2502      	movs	r5, #2
200258b4:	f8df 9110 	ldr.w	r9, [pc, #272]	@ 200259c8 <sif_bbm_init+0x268>
200258b8:	f8d9 4000 	ldr.w	r4, [r9]
200258bc:	b124      	cbz	r4, 200258c8 <sif_bbm_init+0x168>
200258be:	4643      	mov	r3, r8
200258c0:	463a      	mov	r2, r7
200258c2:	4631      	mov	r1, r6
200258c4:	484a      	ldr	r0, [pc, #296]	@ (200259f0 <sif_bbm_init+0x290>)
200258c6:	47a0      	blx	r4
200258c8:	f8d9 3000 	ldr.w	r3, [r9]
200258cc:	b113      	cbz	r3, 200258d4 <sif_bbm_init+0x174>
200258ce:	4629      	mov	r1, r5
200258d0:	4848      	ldr	r0, [pc, #288]	@ (200259f4 <sif_bbm_init+0x294>)
200258d2:	4798      	blx	r3
200258d4:	f035 0002 	bics.w	r0, r5, #2
200258d8:	d164      	bne.n	200259a4 <sif_bbm_init+0x244>
200258da:	f7ff fccb 	bl	20025274 <bbm_get_map_table>
200258de:	4605      	mov	r5, r0
200258e0:	2001      	movs	r0, #1
200258e2:	f7ff fcc7 	bl	20025274 <bbm_get_map_table>
200258e6:	f8d9 6000 	ldr.w	r6, [r9]
200258ea:	4604      	mov	r4, r0
200258ec:	b13e      	cbz	r6, 200258fe <sif_bbm_init+0x19e>
200258ee:	4a3b      	ldr	r2, [pc, #236]	@ (200259dc <sif_bbm_init+0x27c>)
200258f0:	4629      	mov	r1, r5
200258f2:	8a53      	ldrh	r3, [r2, #18]
200258f4:	9300      	str	r3, [sp, #0]
200258f6:	8a12      	ldrh	r2, [r2, #16]
200258f8:	4603      	mov	r3, r0
200258fa:	483f      	ldr	r0, [pc, #252]	@ (200259f8 <sif_bbm_init+0x298>)
200258fc:	47b0      	blx	r6
200258fe:	42a5      	cmp	r5, r4
20025900:	4c37      	ldr	r4, [pc, #220]	@ (200259e0 <sif_bbm_init+0x280>)
20025902:	dd35      	ble.n	20025970 <sif_bbm_init+0x210>
20025904:	f44f 7202 	mov.w	r2, #520	@ 0x208
20025908:	4621      	mov	r1, r4
2002590a:	18a0      	adds	r0, r4, r2
2002590c:	f000 fd91 	bl	20026432 <memcpy>
20025910:	f894 320f 	ldrb.w	r3, [r4, #527]	@ 0x20f
20025914:	2110      	movs	r1, #16
20025916:	f043 0380 	orr.w	r3, r3, #128	@ 0x80
2002591a:	f884 320f 	strb.w	r3, [r4, #527]	@ 0x20f
2002591e:	f504 7002 	add.w	r0, r4, #520	@ 0x208
20025922:	f7ff fbf3 	bl	2002510c <bbm_crc_check>
20025926:	f8c4 0218 	str.w	r0, [r4, #536]	@ 0x218
2002592a:	2001      	movs	r0, #1
2002592c:	4b2b      	ldr	r3, [pc, #172]	@ (200259dc <sif_bbm_init+0x27c>)
2002592e:	8a59      	ldrh	r1, [r3, #18]
20025930:	f7ff fdb8 	bl	200254a4 <bbm_write_talbe.isra.0>
20025934:	6822      	ldr	r2, [r4, #0]
20025936:	4b2c      	ldr	r3, [pc, #176]	@ (200259e8 <sif_bbm_init+0x288>)
20025938:	429a      	cmp	r2, r3
2002593a:	d12d      	bne.n	20025998 <sif_bbm_init+0x238>
2002593c:	4828      	ldr	r0, [pc, #160]	@ (200259e0 <sif_bbm_init+0x280>)
2002593e:	f7ff fb95 	bl	2002506c <bbm_map_check.part.0>
20025942:	f8d9 4000 	ldr.w	r4, [r9]
20025946:	b12c      	cbz	r4, 20025954 <sif_bbm_init+0x1f4>
20025948:	4b2c      	ldr	r3, [pc, #176]	@ (200259fc <sif_bbm_init+0x29c>)
2002594a:	4924      	ldr	r1, [pc, #144]	@ (200259dc <sif_bbm_init+0x27c>)
2002594c:	482c      	ldr	r0, [pc, #176]	@ (20025a00 <sif_bbm_init+0x2a0>)
2002594e:	f5a3 7202 	sub.w	r2, r3, #520	@ 0x208
20025952:	47a0      	blx	r4
20025954:	f8d9 3000 	ldr.w	r3, [r9]
20025958:	2b00      	cmp	r3, #0
2002595a:	f43f af10 	beq.w	2002577e <sif_bbm_init+0x1e>
2002595e:	4829      	ldr	r0, [pc, #164]	@ (20025a04 <sif_bbm_init+0x2a4>)
20025960:	e70c      	b.n	2002577c <sif_bbm_init+0x1c>
20025962:	88d9      	ldrh	r1, [r3, #6]
20025964:	2900      	cmp	r1, #0
20025966:	d1a4      	bne.n	200258b2 <sif_bbm_init+0x152>
20025968:	80da      	strh	r2, [r3, #6]
2002596a:	e7a2      	b.n	200258b2 <sif_bbm_init+0x152>
2002596c:	2501      	movs	r5, #1
2002596e:	e7a1      	b.n	200258b4 <sif_bbm_init+0x154>
20025970:	dae0      	bge.n	20025934 <sif_bbm_init+0x1d4>
20025972:	f44f 7202 	mov.w	r2, #520	@ 0x208
20025976:	4620      	mov	r0, r4
20025978:	18a1      	adds	r1, r4, r2
2002597a:	f000 fd5a 	bl	20026432 <memcpy>
2002597e:	79e3      	ldrb	r3, [r4, #7]
20025980:	2110      	movs	r1, #16
20025982:	f023 0380 	bic.w	r3, r3, #128	@ 0x80
20025986:	71e3      	strb	r3, [r4, #7]
20025988:	4620      	mov	r0, r4
2002598a:	f7ff fbbf 	bl	2002510c <bbm_crc_check>
2002598e:	4b13      	ldr	r3, [pc, #76]	@ (200259dc <sif_bbm_init+0x27c>)
20025990:	6120      	str	r0, [r4, #16]
20025992:	8a19      	ldrh	r1, [r3, #16]
20025994:	2000      	movs	r0, #0
20025996:	e7cb      	b.n	20025930 <sif_bbm_init+0x1d0>
20025998:	f8d9 3000 	ldr.w	r3, [r9]
2002599c:	b10b      	cbz	r3, 200259a2 <sif_bbm_init+0x242>
2002599e:	481a      	ldr	r0, [pc, #104]	@ (20025a08 <sif_bbm_init+0x2a8>)
200259a0:	4798      	blx	r3
200259a2:	e7fe      	b.n	200259a2 <sif_bbm_init+0x242>
200259a4:	2d01      	cmp	r5, #1
200259a6:	d102      	bne.n	200259ae <sif_bbm_init+0x24e>
200259a8:	f7ff fdb8 	bl	2002551c <bbm_init_table>
200259ac:	e7c9      	b.n	20025942 <sif_bbm_init+0x1e2>
200259ae:	f8d9 3000 	ldr.w	r3, [r9]
200259b2:	b11b      	cbz	r3, 200259bc <sif_bbm_init+0x25c>
200259b4:	f04f 31ff 	mov.w	r1, #4294967295
200259b8:	4814      	ldr	r0, [pc, #80]	@ (20025a0c <sif_bbm_init+0x2ac>)
200259ba:	4798      	blx	r3
200259bc:	e7fe      	b.n	200259bc <sif_bbm_init+0x25c>
200259be:	f04f 30ff 	mov.w	r0, #4294967295
200259c2:	e6dd      	b.n	20025780 <sif_bbm_init+0x20>
200259c4:	2004ccd4 	.word	0x2004ccd4
200259c8:	2004cccc 	.word	0x2004cccc
200259cc:	20027060 	.word	0x20027060
200259d0:	200449a0 	.word	0x200449a0
200259d4:	2004ccdc 	.word	0x2004ccdc
200259d8:	2004cce0 	.word	0x2004cce0
200259dc:	2004d0f4 	.word	0x2004d0f4
200259e0:	2004cce4 	.word	0x2004cce4
200259e4:	2002708e 	.word	0x2002708e
200259e8:	5366424d 	.word	0x5366424d
200259ec:	2002709a 	.word	0x2002709a
200259f0:	200270b9 	.word	0x200270b9
200259f4:	200270d8 	.word	0x200270d8
200259f8:	200270ea 	.word	0x200270ea
200259fc:	2004ceec 	.word	0x2004ceec
20025a00:	20027145 	.word	0x20027145
20025a04:	20027169 	.word	0x20027169
20025a08:	2002710e 	.word	0x2002710e
20025a0c:	20027124 	.word	0x20027124
20025a10:	2004499c 	.word	0x2004499c
20025a14:	2004ccd8 	.word	0x2004ccd8
20025a18:	2004ccd0 	.word	0x2004ccd0

20025a1c <bbm_set_page_size>:
20025a1c:	4b01      	ldr	r3, [pc, #4]	@ (20025a24 <bbm_set_page_size+0x8>)
20025a1e:	6018      	str	r0, [r3, #0]
20025a20:	4770      	bx	lr
20025a22:	bf00      	nop
20025a24:	2004499c 	.word	0x2004499c

20025a28 <bbm_set_blk_size>:
20025a28:	4b01      	ldr	r3, [pc, #4]	@ (20025a30 <bbm_set_blk_size+0x8>)
20025a2a:	6018      	str	r0, [r3, #0]
20025a2c:	4770      	bx	lr
20025a2e:	bf00      	nop
20025a30:	200449a0 	.word	0x200449a0

20025a34 <sf_crypto_cmac_gen_subkey>:
20025a34:	2300      	movs	r3, #0
20025a36:	b530      	push	{r4, r5, lr}
20025a38:	f100 0210 	add.w	r2, r0, #16
20025a3c:	f101 0410 	add.w	r4, r1, #16
20025a40:	f812 5d01 	ldrb.w	r5, [r2, #-1]!
20025a44:	ea43 0345 	orr.w	r3, r3, r5, lsl #1
20025a48:	f804 3d01 	strb.w	r3, [r4, #-1]!
20025a4c:	7813      	ldrb	r3, [r2, #0]
20025a4e:	4282      	cmp	r2, r0
20025a50:	ea4f 13d3 	mov.w	r3, r3, lsr #7
20025a54:	d1f4      	bne.n	20025a40 <sf_crypto_cmac_gen_subkey+0xc>
20025a56:	f992 3000 	ldrsb.w	r3, [r2]
20025a5a:	2b00      	cmp	r3, #0
20025a5c:	bfbe      	ittt	lt
20025a5e:	7bcb      	ldrblt	r3, [r1, #15]
20025a60:	f083 0387 	eorlt.w	r3, r3, #135	@ 0x87
20025a64:	73cb      	strblt	r3, [r1, #15]
20025a66:	bd30      	pop	{r4, r5, pc}

20025a68 <sf_crypto_aes_cmac_init>:
20025a68:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
20025a6c:	2a20      	cmp	r2, #32
20025a6e:	4604      	mov	r4, r0
20025a70:	460e      	mov	r6, r1
20025a72:	4615      	mov	r5, r2
20025a74:	b08c      	sub	sp, #48	@ 0x30
20025a76:	d12e      	bne.n	20025ad6 <sf_crypto_aes_cmac_init+0x6e>
20025a78:	b380      	cbz	r0, 20025adc <sf_crypto_aes_cmac_init+0x74>
20025a7a:	2710      	movs	r7, #16
20025a7c:	ab04      	add	r3, sp, #16
20025a7e:	6001      	str	r1, [r0, #0]
20025a80:	8082      	strh	r2, [r0, #4]
20025a82:	2100      	movs	r1, #0
20025a84:	463a      	mov	r2, r7
20025a86:	4618      	mov	r0, r3
20025a88:	f000 fc64 	bl	20026354 <memset>
20025a8c:	2300      	movs	r3, #0
20025a8e:	f10d 0820 	add.w	r8, sp, #32
20025a92:	4629      	mov	r1, r5
20025a94:	9000      	str	r0, [sp, #0]
20025a96:	461a      	mov	r2, r3
20025a98:	4630      	mov	r0, r6
20025a9a:	e9cd 7801 	strd	r7, r8, [sp, #4]
20025a9e:	f000 f8da 	bl	20025c56 <sf_crypto_aes_enc_sync>
20025aa2:	4605      	mov	r5, r0
20025aa4:	b100      	cbz	r0, 20025aa8 <sf_crypto_aes_cmac_init+0x40>
20025aa6:	e7fe      	b.n	20025aa6 <sf_crypto_aes_cmac_init+0x3e>
20025aa8:	1da6      	adds	r6, r4, #6
20025aaa:	4631      	mov	r1, r6
20025aac:	4640      	mov	r0, r8
20025aae:	f7ff ffc1 	bl	20025a34 <sf_crypto_cmac_gen_subkey>
20025ab2:	4630      	mov	r0, r6
20025ab4:	f104 0116 	add.w	r1, r4, #22
20025ab8:	f7ff ffbc 	bl	20025a34 <sf_crypto_cmac_gen_subkey>
20025abc:	463a      	mov	r2, r7
20025abe:	4629      	mov	r1, r5
20025ac0:	f104 0028 	add.w	r0, r4, #40	@ 0x28
20025ac4:	f000 fc46 	bl	20026354 <memset>
20025ac8:	f240 1301 	movw	r3, #257	@ 0x101
20025acc:	8723      	strh	r3, [r4, #56]	@ 0x38
20025ace:	4628      	mov	r0, r5
20025ad0:	b00c      	add	sp, #48	@ 0x30
20025ad2:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
20025ad6:	f06f 0502 	mvn.w	r5, #2
20025ada:	e7f8      	b.n	20025ace <sf_crypto_aes_cmac_init+0x66>
20025adc:	f04f 35ff 	mov.w	r5, #4294967295
20025ae0:	e7f5      	b.n	20025ace <sf_crypto_aes_cmac_init+0x66>

20025ae2 <sf_crypto_aes_cmac_calc>:
20025ae2:	e92d 43f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, lr}
20025ae6:	b089      	sub	sp, #36	@ 0x24
20025ae8:	460f      	mov	r7, r1
20025aea:	4604      	mov	r4, r0
20025aec:	9e10      	ldr	r6, [sp, #64]	@ 0x40
20025aee:	b138      	cbz	r0, 20025b00 <sf_crypto_aes_cmac_calc+0x1e>
20025af0:	b136      	cbz	r6, 20025b00 <sf_crypto_aes_cmac_calc+0x1e>
20025af2:	f890 1039 	ldrb.w	r1, [r0, #57]	@ 0x39
20025af6:	2900      	cmp	r1, #0
20025af8:	f000 80aa 	beq.w	20025c50 <sf_crypto_aes_cmac_calc+0x16e>
20025afc:	b11a      	cbz	r2, 20025b06 <sf_crypto_aes_cmac_calc+0x24>
20025afe:	b957      	cbnz	r7, 20025b16 <sf_crypto_aes_cmac_calc+0x34>
20025b00:	f04f 30ff 	mov.w	r0, #4294967295
20025b04:	e0a1      	b.n	20025c4a <sf_crypto_aes_cmac_calc+0x168>
20025b06:	f890 1038 	ldrb.w	r1, [r0, #56]	@ 0x38
20025b0a:	b109      	cbz	r1, 20025b10 <sf_crypto_aes_cmac_calc+0x2e>
20025b0c:	2b00      	cmp	r3, #0
20025b0e:	d16e      	bne.n	20025bee <sf_crypto_aes_cmac_calc+0x10c>
20025b10:	f06f 0003 	mvn.w	r0, #3
20025b14:	e099      	b.n	20025c4a <sf_crypto_aes_cmac_calc+0x168>
20025b16:	f002 000f 	and.w	r0, r2, #15
20025b1a:	b973      	cbnz	r3, 20025b3a <sf_crypto_aes_cmac_calc+0x58>
20025b1c:	2800      	cmp	r0, #0
20025b1e:	d1f7      	bne.n	20025b10 <sf_crypto_aes_cmac_calc+0x2e>
20025b20:	e9cd 2601 	strd	r2, r6, [sp, #4]
20025b24:	9700      	str	r7, [sp, #0]
20025b26:	2303      	movs	r3, #3
20025b28:	88a1      	ldrh	r1, [r4, #4]
20025b2a:	6820      	ldr	r0, [r4, #0]
20025b2c:	f104 0228 	add.w	r2, r4, #40	@ 0x28
20025b30:	f000 f891 	bl	20025c56 <sf_crypto_aes_enc_sync>
20025b34:	2800      	cmp	r0, #0
20025b36:	d07b      	beq.n	20025c30 <sf_crypto_aes_cmac_calc+0x14e>
20025b38:	e7fe      	b.n	20025b38 <sf_crypto_aes_cmac_calc+0x56>
20025b3a:	320f      	adds	r2, #15
20025b3c:	ea4f 1812 	mov.w	r8, r2, lsr #4
20025b40:	f108 31ff 	add.w	r1, r8, #4294967295
20025b44:	eb07 1101 	add.w	r1, r7, r1, lsl #4
20025b48:	b3c0      	cbz	r0, 20025bbc <sf_crypto_aes_cmac_calc+0xda>
20025b4a:	f1c0 0910 	rsb	r9, r0, #16
20025b4e:	fa1f f989 	uxth.w	r9, r9
20025b52:	f1c9 0510 	rsb	r5, r9, #16
20025b56:	462a      	mov	r2, r5
20025b58:	a804      	add	r0, sp, #16
20025b5a:	f000 fc6a 	bl	20026432 <memcpy>
20025b5e:	f105 0320 	add.w	r3, r5, #32
20025b62:	eb0d 0203 	add.w	r2, sp, r3
20025b66:	2380      	movs	r3, #128	@ 0x80
20025b68:	f802 3c10 	strb.w	r3, [r2, #-16]
20025b6c:	ab08      	add	r3, sp, #32
20025b6e:	eba3 0209 	sub.w	r2, r3, r9
20025b72:	2100      	movs	r1, #0
20025b74:	2301      	movs	r3, #1
20025b76:	454b      	cmp	r3, r9
20025b78:	d33f      	bcc.n	20025bfa <sf_crypto_aes_cmac_calc+0x118>
20025b7a:	aa04      	add	r2, sp, #16
20025b7c:	f104 0315 	add.w	r3, r4, #21
20025b80:	f104 0025 	add.w	r0, r4, #37	@ 0x25
20025b84:	7811      	ldrb	r1, [r2, #0]
20025b86:	f813 5f01 	ldrb.w	r5, [r3, #1]!
20025b8a:	4069      	eors	r1, r5
20025b8c:	4283      	cmp	r3, r0
20025b8e:	f802 1b01 	strb.w	r1, [r2], #1
20025b92:	d1f7      	bne.n	20025b84 <sf_crypto_aes_cmac_calc+0xa2>
20025b94:	f1b8 0f01 	cmp.w	r8, #1
20025b98:	f104 0528 	add.w	r5, r4, #40	@ 0x28
20025b9c:	d93b      	bls.n	20025c16 <sf_crypto_aes_cmac_calc+0x134>
20025b9e:	f108 38ff 	add.w	r8, r8, #4294967295
20025ba2:	ea4f 1308 	mov.w	r3, r8, lsl #4
20025ba6:	e9cd 7300 	strd	r7, r3, [sp]
20025baa:	9602      	str	r6, [sp, #8]
20025bac:	2303      	movs	r3, #3
20025bae:	462a      	mov	r2, r5
20025bb0:	88a1      	ldrh	r1, [r4, #4]
20025bb2:	6820      	ldr	r0, [r4, #0]
20025bb4:	f000 f84f 	bl	20025c56 <sf_crypto_aes_enc_sync>
20025bb8:	b318      	cbz	r0, 20025c02 <sf_crypto_aes_cmac_calc+0x120>
20025bba:	e7fe      	b.n	20025bba <sf_crypto_aes_cmac_calc+0xd8>
20025bbc:	460b      	mov	r3, r1
20025bbe:	ad04      	add	r5, sp, #16
20025bc0:	f101 0c10 	add.w	ip, r1, #16
20025bc4:	462a      	mov	r2, r5
20025bc6:	6818      	ldr	r0, [r3, #0]
20025bc8:	6859      	ldr	r1, [r3, #4]
20025bca:	3308      	adds	r3, #8
20025bcc:	c203      	stmia	r2!, {r0, r1}
20025bce:	4563      	cmp	r3, ip
20025bd0:	4615      	mov	r5, r2
20025bd2:	d1f7      	bne.n	20025bc4 <sf_crypto_aes_cmac_calc+0xe2>
20025bd4:	ab04      	add	r3, sp, #16
20025bd6:	1d62      	adds	r2, r4, #5
20025bd8:	f104 0015 	add.w	r0, r4, #21
20025bdc:	7819      	ldrb	r1, [r3, #0]
20025bde:	f812 5f01 	ldrb.w	r5, [r2, #1]!
20025be2:	4069      	eors	r1, r5
20025be4:	4282      	cmp	r2, r0
20025be6:	f803 1b01 	strb.w	r1, [r3], #1
20025bea:	d1f7      	bne.n	20025bdc <sf_crypto_aes_cmac_calc+0xfa>
20025bec:	e7d2      	b.n	20025b94 <sf_crypto_aes_cmac_calc+0xb2>
20025bee:	4615      	mov	r5, r2
20025bf0:	f04f 0910 	mov.w	r9, #16
20025bf4:	f04f 0801 	mov.w	r8, #1
20025bf8:	e7b1      	b.n	20025b5e <sf_crypto_aes_cmac_calc+0x7c>
20025bfa:	f802 1f01 	strb.w	r1, [r2, #1]!
20025bfe:	3301      	adds	r3, #1
20025c00:	e7b9      	b.n	20025b76 <sf_crypto_aes_cmac_calc+0x94>
20025c02:	4633      	mov	r3, r6
20025c04:	462a      	mov	r2, r5
20025c06:	f106 0110 	add.w	r1, r6, #16
20025c0a:	f853 0b04 	ldr.w	r0, [r3], #4
20025c0e:	428b      	cmp	r3, r1
20025c10:	f842 0b04 	str.w	r0, [r2], #4
20025c14:	d1f9      	bne.n	20025c0a <sf_crypto_aes_cmac_calc+0x128>
20025c16:	2310      	movs	r3, #16
20025c18:	9301      	str	r3, [sp, #4]
20025c1a:	446b      	add	r3, sp
20025c1c:	9300      	str	r3, [sp, #0]
20025c1e:	9602      	str	r6, [sp, #8]
20025c20:	2303      	movs	r3, #3
20025c22:	462a      	mov	r2, r5
20025c24:	88a1      	ldrh	r1, [r4, #4]
20025c26:	6820      	ldr	r0, [r4, #0]
20025c28:	f000 f815 	bl	20025c56 <sf_crypto_aes_enc_sync>
20025c2c:	b100      	cbz	r0, 20025c30 <sf_crypto_aes_cmac_calc+0x14e>
20025c2e:	e7fe      	b.n	20025c2e <sf_crypto_aes_cmac_calc+0x14c>
20025c30:	f104 0328 	add.w	r3, r4, #40	@ 0x28
20025c34:	f106 0210 	add.w	r2, r6, #16
20025c38:	f856 1b04 	ldr.w	r1, [r6], #4
20025c3c:	4296      	cmp	r6, r2
20025c3e:	f843 1b04 	str.w	r1, [r3], #4
20025c42:	d1f9      	bne.n	20025c38 <sf_crypto_aes_cmac_calc+0x156>
20025c44:	2000      	movs	r0, #0
20025c46:	f884 0038 	strb.w	r0, [r4, #56]	@ 0x38
20025c4a:	b009      	add	sp, #36	@ 0x24
20025c4c:	e8bd 83f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, pc}
20025c50:	f06f 0001 	mvn.w	r0, #1
20025c54:	e7f9      	b.n	20025c4a <sf_crypto_aes_cmac_calc+0x168>

20025c56 <sf_crypto_aes_enc_sync>:
20025c56:	b508      	push	{r3, lr}
20025c58:	f7fb ff80 	bl	20021b5c <HAL_AES_init>
20025c5c:	b100      	cbz	r0, 20025c60 <sf_crypto_aes_enc_sync+0xa>
20025c5e:	e7fe      	b.n	20025c5e <sf_crypto_aes_enc_sync+0x8>
20025c60:	2001      	movs	r0, #1
20025c62:	e9dd 3203 	ldrd	r3, r2, [sp, #12]
20025c66:	9902      	ldr	r1, [sp, #8]
20025c68:	f7fb ffbe 	bl	20021be8 <HAL_AES_run>
20025c6c:	b100      	cbz	r0, 20025c70 <sf_crypto_aes_enc_sync+0x1a>
20025c6e:	e7fe      	b.n	20025c6e <sf_crypto_aes_enc_sync+0x18>
20025c70:	bd08      	pop	{r3, pc}
	...

20025c74 <sbrk_aligned>:
20025c74:	b570      	push	{r4, r5, r6, lr}
20025c76:	4e0f      	ldr	r6, [pc, #60]	@ (20025cb4 <sbrk_aligned+0x40>)
20025c78:	460c      	mov	r4, r1
20025c7a:	4605      	mov	r5, r0
20025c7c:	6831      	ldr	r1, [r6, #0]
20025c7e:	b911      	cbnz	r1, 20025c86 <sbrk_aligned+0x12>
20025c80:	f000 fba4 	bl	200263cc <_sbrk_r>
20025c84:	6030      	str	r0, [r6, #0]
20025c86:	4621      	mov	r1, r4
20025c88:	4628      	mov	r0, r5
20025c8a:	f000 fb9f 	bl	200263cc <_sbrk_r>
20025c8e:	1c43      	adds	r3, r0, #1
20025c90:	d103      	bne.n	20025c9a <sbrk_aligned+0x26>
20025c92:	f04f 34ff 	mov.w	r4, #4294967295
20025c96:	4620      	mov	r0, r4
20025c98:	bd70      	pop	{r4, r5, r6, pc}
20025c9a:	1cc4      	adds	r4, r0, #3
20025c9c:	f024 0403 	bic.w	r4, r4, #3
20025ca0:	42a0      	cmp	r0, r4
20025ca2:	d0f8      	beq.n	20025c96 <sbrk_aligned+0x22>
20025ca4:	1a21      	subs	r1, r4, r0
20025ca6:	4628      	mov	r0, r5
20025ca8:	f000 fb90 	bl	200263cc <_sbrk_r>
20025cac:	3001      	adds	r0, #1
20025cae:	d1f2      	bne.n	20025c96 <sbrk_aligned+0x22>
20025cb0:	e7ef      	b.n	20025c92 <sbrk_aligned+0x1e>
20025cb2:	bf00      	nop
20025cb4:	2004d10c 	.word	0x2004d10c

20025cb8 <_malloc_r>:
20025cb8:	e92d 43f8 	stmdb	sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
20025cbc:	1ccd      	adds	r5, r1, #3
20025cbe:	4606      	mov	r6, r0
20025cc0:	f025 0503 	bic.w	r5, r5, #3
20025cc4:	3508      	adds	r5, #8
20025cc6:	2d0c      	cmp	r5, #12
20025cc8:	bf38      	it	cc
20025cca:	250c      	movcc	r5, #12
20025ccc:	2d00      	cmp	r5, #0
20025cce:	db01      	blt.n	20025cd4 <_malloc_r+0x1c>
20025cd0:	42a9      	cmp	r1, r5
20025cd2:	d904      	bls.n	20025cde <_malloc_r+0x26>
20025cd4:	230c      	movs	r3, #12
20025cd6:	6033      	str	r3, [r6, #0]
20025cd8:	2000      	movs	r0, #0
20025cda:	e8bd 83f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
20025cde:	f8df 80d4 	ldr.w	r8, [pc, #212]	@ 20025db4 <_malloc_r+0xfc>
20025ce2:	f000 f869 	bl	20025db8 <__malloc_lock>
20025ce6:	f8d8 3000 	ldr.w	r3, [r8]
20025cea:	461c      	mov	r4, r3
20025cec:	bb44      	cbnz	r4, 20025d40 <_malloc_r+0x88>
20025cee:	4629      	mov	r1, r5
20025cf0:	4630      	mov	r0, r6
20025cf2:	f7ff ffbf 	bl	20025c74 <sbrk_aligned>
20025cf6:	1c43      	adds	r3, r0, #1
20025cf8:	4604      	mov	r4, r0
20025cfa:	d158      	bne.n	20025dae <_malloc_r+0xf6>
20025cfc:	f8d8 4000 	ldr.w	r4, [r8]
20025d00:	4627      	mov	r7, r4
20025d02:	2f00      	cmp	r7, #0
20025d04:	d143      	bne.n	20025d8e <_malloc_r+0xd6>
20025d06:	2c00      	cmp	r4, #0
20025d08:	d04b      	beq.n	20025da2 <_malloc_r+0xea>
20025d0a:	6823      	ldr	r3, [r4, #0]
20025d0c:	4639      	mov	r1, r7
20025d0e:	4630      	mov	r0, r6
20025d10:	eb04 0903 	add.w	r9, r4, r3
20025d14:	f000 fb5a 	bl	200263cc <_sbrk_r>
20025d18:	4581      	cmp	r9, r0
20025d1a:	d142      	bne.n	20025da2 <_malloc_r+0xea>
20025d1c:	6821      	ldr	r1, [r4, #0]
20025d1e:	4630      	mov	r0, r6
20025d20:	1a6d      	subs	r5, r5, r1
20025d22:	4629      	mov	r1, r5
20025d24:	f7ff ffa6 	bl	20025c74 <sbrk_aligned>
20025d28:	3001      	adds	r0, #1
20025d2a:	d03a      	beq.n	20025da2 <_malloc_r+0xea>
20025d2c:	6823      	ldr	r3, [r4, #0]
20025d2e:	442b      	add	r3, r5
20025d30:	6023      	str	r3, [r4, #0]
20025d32:	f8d8 3000 	ldr.w	r3, [r8]
20025d36:	685a      	ldr	r2, [r3, #4]
20025d38:	bb62      	cbnz	r2, 20025d94 <_malloc_r+0xdc>
20025d3a:	f8c8 7000 	str.w	r7, [r8]
20025d3e:	e00f      	b.n	20025d60 <_malloc_r+0xa8>
20025d40:	6822      	ldr	r2, [r4, #0]
20025d42:	1b52      	subs	r2, r2, r5
20025d44:	d420      	bmi.n	20025d88 <_malloc_r+0xd0>
20025d46:	2a0b      	cmp	r2, #11
20025d48:	d917      	bls.n	20025d7a <_malloc_r+0xc2>
20025d4a:	1961      	adds	r1, r4, r5
20025d4c:	42a3      	cmp	r3, r4
20025d4e:	6025      	str	r5, [r4, #0]
20025d50:	bf18      	it	ne
20025d52:	6059      	strne	r1, [r3, #4]
20025d54:	6863      	ldr	r3, [r4, #4]
20025d56:	bf08      	it	eq
20025d58:	f8c8 1000 	streq.w	r1, [r8]
20025d5c:	5162      	str	r2, [r4, r5]
20025d5e:	604b      	str	r3, [r1, #4]
20025d60:	4630      	mov	r0, r6
20025d62:	f000 f82f 	bl	20025dc4 <__malloc_unlock>
20025d66:	f104 000b 	add.w	r0, r4, #11
20025d6a:	1d23      	adds	r3, r4, #4
20025d6c:	f020 0007 	bic.w	r0, r0, #7
20025d70:	1ac2      	subs	r2, r0, r3
20025d72:	bf1c      	itt	ne
20025d74:	1a1b      	subne	r3, r3, r0
20025d76:	50a3      	strne	r3, [r4, r2]
20025d78:	e7af      	b.n	20025cda <_malloc_r+0x22>
20025d7a:	6862      	ldr	r2, [r4, #4]
20025d7c:	42a3      	cmp	r3, r4
20025d7e:	bf0c      	ite	eq
20025d80:	f8c8 2000 	streq.w	r2, [r8]
20025d84:	605a      	strne	r2, [r3, #4]
20025d86:	e7eb      	b.n	20025d60 <_malloc_r+0xa8>
20025d88:	4623      	mov	r3, r4
20025d8a:	6864      	ldr	r4, [r4, #4]
20025d8c:	e7ae      	b.n	20025cec <_malloc_r+0x34>
20025d8e:	463c      	mov	r4, r7
20025d90:	687f      	ldr	r7, [r7, #4]
20025d92:	e7b6      	b.n	20025d02 <_malloc_r+0x4a>
20025d94:	461a      	mov	r2, r3
20025d96:	685b      	ldr	r3, [r3, #4]
20025d98:	42a3      	cmp	r3, r4
20025d9a:	d1fb      	bne.n	20025d94 <_malloc_r+0xdc>
20025d9c:	2300      	movs	r3, #0
20025d9e:	6053      	str	r3, [r2, #4]
20025da0:	e7de      	b.n	20025d60 <_malloc_r+0xa8>
20025da2:	230c      	movs	r3, #12
20025da4:	4630      	mov	r0, r6
20025da6:	6033      	str	r3, [r6, #0]
20025da8:	f000 f80c 	bl	20025dc4 <__malloc_unlock>
20025dac:	e794      	b.n	20025cd8 <_malloc_r+0x20>
20025dae:	6005      	str	r5, [r0, #0]
20025db0:	e7d6      	b.n	20025d60 <_malloc_r+0xa8>
20025db2:	bf00      	nop
20025db4:	2004d110 	.word	0x2004d110

20025db8 <__malloc_lock>:
20025db8:	4801      	ldr	r0, [pc, #4]	@ (20025dc0 <__malloc_lock+0x8>)
20025dba:	f000 bb2a 	b.w	20026412 <__retarget_lock_acquire_recursive>
20025dbe:	bf00      	nop
20025dc0:	2004d254 	.word	0x2004d254

20025dc4 <__malloc_unlock>:
20025dc4:	4801      	ldr	r0, [pc, #4]	@ (20025dcc <__malloc_unlock+0x8>)
20025dc6:	f000 bb25 	b.w	20026414 <__retarget_lock_release_recursive>
20025dca:	bf00      	nop
20025dcc:	2004d254 	.word	0x2004d254

20025dd0 <__sflush_r>:
20025dd0:	f9b1 200c 	ldrsh.w	r2, [r1, #12]
20025dd4:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
20025dd8:	0716      	lsls	r6, r2, #28
20025dda:	4605      	mov	r5, r0
20025ddc:	460c      	mov	r4, r1
20025dde:	d451      	bmi.n	20025e84 <__sflush_r+0xb4>
20025de0:	684b      	ldr	r3, [r1, #4]
20025de2:	2b00      	cmp	r3, #0
20025de4:	dc02      	bgt.n	20025dec <__sflush_r+0x1c>
20025de6:	6c0b      	ldr	r3, [r1, #64]	@ 0x40
20025de8:	2b00      	cmp	r3, #0
20025dea:	dd49      	ble.n	20025e80 <__sflush_r+0xb0>
20025dec:	6ae6      	ldr	r6, [r4, #44]	@ 0x2c
20025dee:	2e00      	cmp	r6, #0
20025df0:	d046      	beq.n	20025e80 <__sflush_r+0xb0>
20025df2:	2300      	movs	r3, #0
20025df4:	f412 5280 	ands.w	r2, r2, #4096	@ 0x1000
20025df8:	682f      	ldr	r7, [r5, #0]
20025dfa:	602b      	str	r3, [r5, #0]
20025dfc:	d031      	beq.n	20025e62 <__sflush_r+0x92>
20025dfe:	6d62      	ldr	r2, [r4, #84]	@ 0x54
20025e00:	89a3      	ldrh	r3, [r4, #12]
20025e02:	0759      	lsls	r1, r3, #29
20025e04:	d505      	bpl.n	20025e12 <__sflush_r+0x42>
20025e06:	6863      	ldr	r3, [r4, #4]
20025e08:	1ad2      	subs	r2, r2, r3
20025e0a:	6b63      	ldr	r3, [r4, #52]	@ 0x34
20025e0c:	b10b      	cbz	r3, 20025e12 <__sflush_r+0x42>
20025e0e:	6c23      	ldr	r3, [r4, #64]	@ 0x40
20025e10:	1ad2      	subs	r2, r2, r3
20025e12:	2300      	movs	r3, #0
20025e14:	6ae6      	ldr	r6, [r4, #44]	@ 0x2c
20025e16:	6a21      	ldr	r1, [r4, #32]
20025e18:	4628      	mov	r0, r5
20025e1a:	47b0      	blx	r6
20025e1c:	1c42      	adds	r2, r0, #1
20025e1e:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
20025e22:	d106      	bne.n	20025e32 <__sflush_r+0x62>
20025e24:	6829      	ldr	r1, [r5, #0]
20025e26:	291d      	cmp	r1, #29
20025e28:	d845      	bhi.n	20025eb6 <__sflush_r+0xe6>
20025e2a:	4a28      	ldr	r2, [pc, #160]	@ (20025ecc <__sflush_r+0xfc>)
20025e2c:	40ca      	lsrs	r2, r1
20025e2e:	07d6      	lsls	r6, r2, #31
20025e30:	d541      	bpl.n	20025eb6 <__sflush_r+0xe6>
20025e32:	2200      	movs	r2, #0
20025e34:	04d9      	lsls	r1, r3, #19
20025e36:	6062      	str	r2, [r4, #4]
20025e38:	6922      	ldr	r2, [r4, #16]
20025e3a:	6022      	str	r2, [r4, #0]
20025e3c:	d504      	bpl.n	20025e48 <__sflush_r+0x78>
20025e3e:	1c42      	adds	r2, r0, #1
20025e40:	d101      	bne.n	20025e46 <__sflush_r+0x76>
20025e42:	682b      	ldr	r3, [r5, #0]
20025e44:	b903      	cbnz	r3, 20025e48 <__sflush_r+0x78>
20025e46:	6560      	str	r0, [r4, #84]	@ 0x54
20025e48:	6b61      	ldr	r1, [r4, #52]	@ 0x34
20025e4a:	602f      	str	r7, [r5, #0]
20025e4c:	b1c1      	cbz	r1, 20025e80 <__sflush_r+0xb0>
20025e4e:	f104 0344 	add.w	r3, r4, #68	@ 0x44
20025e52:	4299      	cmp	r1, r3
20025e54:	d002      	beq.n	20025e5c <__sflush_r+0x8c>
20025e56:	4628      	mov	r0, r5
20025e58:	f000 faf8 	bl	2002644c <_free_r>
20025e5c:	2300      	movs	r3, #0
20025e5e:	6363      	str	r3, [r4, #52]	@ 0x34
20025e60:	e00e      	b.n	20025e80 <__sflush_r+0xb0>
20025e62:	2301      	movs	r3, #1
20025e64:	6a21      	ldr	r1, [r4, #32]
20025e66:	4628      	mov	r0, r5
20025e68:	47b0      	blx	r6
20025e6a:	4602      	mov	r2, r0
20025e6c:	1c50      	adds	r0, r2, #1
20025e6e:	d1c7      	bne.n	20025e00 <__sflush_r+0x30>
20025e70:	682b      	ldr	r3, [r5, #0]
20025e72:	2b00      	cmp	r3, #0
20025e74:	d0c4      	beq.n	20025e00 <__sflush_r+0x30>
20025e76:	2b1d      	cmp	r3, #29
20025e78:	d001      	beq.n	20025e7e <__sflush_r+0xae>
20025e7a:	2b16      	cmp	r3, #22
20025e7c:	d119      	bne.n	20025eb2 <__sflush_r+0xe2>
20025e7e:	602f      	str	r7, [r5, #0]
20025e80:	2000      	movs	r0, #0
20025e82:	e01d      	b.n	20025ec0 <__sflush_r+0xf0>
20025e84:	690f      	ldr	r7, [r1, #16]
20025e86:	2f00      	cmp	r7, #0
20025e88:	d0fa      	beq.n	20025e80 <__sflush_r+0xb0>
20025e8a:	0793      	lsls	r3, r2, #30
20025e8c:	680e      	ldr	r6, [r1, #0]
20025e8e:	600f      	str	r7, [r1, #0]
20025e90:	bf0c      	ite	eq
20025e92:	694b      	ldreq	r3, [r1, #20]
20025e94:	2300      	movne	r3, #0
20025e96:	eba6 0807 	sub.w	r8, r6, r7
20025e9a:	608b      	str	r3, [r1, #8]
20025e9c:	f1b8 0f00 	cmp.w	r8, #0
20025ea0:	ddee      	ble.n	20025e80 <__sflush_r+0xb0>
20025ea2:	4643      	mov	r3, r8
20025ea4:	463a      	mov	r2, r7
20025ea6:	6a21      	ldr	r1, [r4, #32]
20025ea8:	4628      	mov	r0, r5
20025eaa:	6aa6      	ldr	r6, [r4, #40]	@ 0x28
20025eac:	47b0      	blx	r6
20025eae:	2800      	cmp	r0, #0
20025eb0:	dc08      	bgt.n	20025ec4 <__sflush_r+0xf4>
20025eb2:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
20025eb6:	f043 0340 	orr.w	r3, r3, #64	@ 0x40
20025eba:	f04f 30ff 	mov.w	r0, #4294967295
20025ebe:	81a3      	strh	r3, [r4, #12]
20025ec0:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
20025ec4:	4407      	add	r7, r0
20025ec6:	eba8 0800 	sub.w	r8, r8, r0
20025eca:	e7e7      	b.n	20025e9c <__sflush_r+0xcc>
20025ecc:	20400001 	.word	0x20400001

20025ed0 <_fflush_r>:
20025ed0:	b538      	push	{r3, r4, r5, lr}
20025ed2:	690b      	ldr	r3, [r1, #16]
20025ed4:	4605      	mov	r5, r0
20025ed6:	460c      	mov	r4, r1
20025ed8:	b913      	cbnz	r3, 20025ee0 <_fflush_r+0x10>
20025eda:	2500      	movs	r5, #0
20025edc:	4628      	mov	r0, r5
20025ede:	bd38      	pop	{r3, r4, r5, pc}
20025ee0:	b118      	cbz	r0, 20025eea <_fflush_r+0x1a>
20025ee2:	6a03      	ldr	r3, [r0, #32]
20025ee4:	b90b      	cbnz	r3, 20025eea <_fflush_r+0x1a>
20025ee6:	f000 f8a9 	bl	2002603c <__sinit>
20025eea:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
20025eee:	2b00      	cmp	r3, #0
20025ef0:	d0f3      	beq.n	20025eda <_fflush_r+0xa>
20025ef2:	6e62      	ldr	r2, [r4, #100]	@ 0x64
20025ef4:	07d0      	lsls	r0, r2, #31
20025ef6:	d404      	bmi.n	20025f02 <_fflush_r+0x32>
20025ef8:	0599      	lsls	r1, r3, #22
20025efa:	d402      	bmi.n	20025f02 <_fflush_r+0x32>
20025efc:	6da0      	ldr	r0, [r4, #88]	@ 0x58
20025efe:	f000 fa88 	bl	20026412 <__retarget_lock_acquire_recursive>
20025f02:	4628      	mov	r0, r5
20025f04:	4621      	mov	r1, r4
20025f06:	f7ff ff63 	bl	20025dd0 <__sflush_r>
20025f0a:	6e63      	ldr	r3, [r4, #100]	@ 0x64
20025f0c:	4605      	mov	r5, r0
20025f0e:	07da      	lsls	r2, r3, #31
20025f10:	d4e4      	bmi.n	20025edc <_fflush_r+0xc>
20025f12:	89a3      	ldrh	r3, [r4, #12]
20025f14:	059b      	lsls	r3, r3, #22
20025f16:	d4e1      	bmi.n	20025edc <_fflush_r+0xc>
20025f18:	6da0      	ldr	r0, [r4, #88]	@ 0x58
20025f1a:	f000 fa7b 	bl	20026414 <__retarget_lock_release_recursive>
20025f1e:	e7dd      	b.n	20025edc <_fflush_r+0xc>

20025f20 <std>:
20025f20:	2300      	movs	r3, #0
20025f22:	b510      	push	{r4, lr}
20025f24:	4604      	mov	r4, r0
20025f26:	6083      	str	r3, [r0, #8]
20025f28:	8181      	strh	r1, [r0, #12]
20025f2a:	4619      	mov	r1, r3
20025f2c:	6643      	str	r3, [r0, #100]	@ 0x64
20025f2e:	81c2      	strh	r2, [r0, #14]
20025f30:	2208      	movs	r2, #8
20025f32:	6183      	str	r3, [r0, #24]
20025f34:	e9c0 3300 	strd	r3, r3, [r0]
20025f38:	e9c0 3304 	strd	r3, r3, [r0, #16]
20025f3c:	305c      	adds	r0, #92	@ 0x5c
20025f3e:	f000 fa09 	bl	20026354 <memset>
20025f42:	4b0d      	ldr	r3, [pc, #52]	@ (20025f78 <std+0x58>)
20025f44:	6224      	str	r4, [r4, #32]
20025f46:	6263      	str	r3, [r4, #36]	@ 0x24
20025f48:	4b0c      	ldr	r3, [pc, #48]	@ (20025f7c <std+0x5c>)
20025f4a:	62a3      	str	r3, [r4, #40]	@ 0x28
20025f4c:	4b0c      	ldr	r3, [pc, #48]	@ (20025f80 <std+0x60>)
20025f4e:	62e3      	str	r3, [r4, #44]	@ 0x2c
20025f50:	4b0c      	ldr	r3, [pc, #48]	@ (20025f84 <std+0x64>)
20025f52:	6323      	str	r3, [r4, #48]	@ 0x30
20025f54:	4b0c      	ldr	r3, [pc, #48]	@ (20025f88 <std+0x68>)
20025f56:	429c      	cmp	r4, r3
20025f58:	d006      	beq.n	20025f68 <std+0x48>
20025f5a:	f103 0268 	add.w	r2, r3, #104	@ 0x68
20025f5e:	4294      	cmp	r4, r2
20025f60:	d002      	beq.n	20025f68 <std+0x48>
20025f62:	33d0      	adds	r3, #208	@ 0xd0
20025f64:	429c      	cmp	r4, r3
20025f66:	d105      	bne.n	20025f74 <std+0x54>
20025f68:	f104 0058 	add.w	r0, r4, #88	@ 0x58
20025f6c:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
20025f70:	f000 ba4e 	b.w	20026410 <__retarget_lock_init_recursive>
20025f74:	bd10      	pop	{r4, pc}
20025f76:	bf00      	nop
20025f78:	20026189 	.word	0x20026189
20025f7c:	200261ab 	.word	0x200261ab
20025f80:	200261e3 	.word	0x200261e3
20025f84:	20026209 	.word	0x20026209
20025f88:	2004d114 	.word	0x2004d114

20025f8c <stdio_exit_handler>:
20025f8c:	4a02      	ldr	r2, [pc, #8]	@ (20025f98 <stdio_exit_handler+0xc>)
20025f8e:	4903      	ldr	r1, [pc, #12]	@ (20025f9c <stdio_exit_handler+0x10>)
20025f90:	4803      	ldr	r0, [pc, #12]	@ (20025fa0 <stdio_exit_handler+0x14>)
20025f92:	f000 b86b 	b.w	2002606c <_fwalk_sglue>
20025f96:	bf00      	nop
20025f98:	200449a4 	.word	0x200449a4
20025f9c:	20025ed1 	.word	0x20025ed1
20025fa0:	200449b4 	.word	0x200449b4

20025fa4 <cleanup_stdio>:
20025fa4:	6841      	ldr	r1, [r0, #4]
20025fa6:	4b0c      	ldr	r3, [pc, #48]	@ (20025fd8 <cleanup_stdio+0x34>)
20025fa8:	4299      	cmp	r1, r3
20025faa:	b510      	push	{r4, lr}
20025fac:	4604      	mov	r4, r0
20025fae:	d001      	beq.n	20025fb4 <cleanup_stdio+0x10>
20025fb0:	f7ff ff8e 	bl	20025ed0 <_fflush_r>
20025fb4:	68a1      	ldr	r1, [r4, #8]
20025fb6:	4b09      	ldr	r3, [pc, #36]	@ (20025fdc <cleanup_stdio+0x38>)
20025fb8:	4299      	cmp	r1, r3
20025fba:	d002      	beq.n	20025fc2 <cleanup_stdio+0x1e>
20025fbc:	4620      	mov	r0, r4
20025fbe:	f7ff ff87 	bl	20025ed0 <_fflush_r>
20025fc2:	68e1      	ldr	r1, [r4, #12]
20025fc4:	4b06      	ldr	r3, [pc, #24]	@ (20025fe0 <cleanup_stdio+0x3c>)
20025fc6:	4299      	cmp	r1, r3
20025fc8:	d004      	beq.n	20025fd4 <cleanup_stdio+0x30>
20025fca:	4620      	mov	r0, r4
20025fcc:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
20025fd0:	f7ff bf7e 	b.w	20025ed0 <_fflush_r>
20025fd4:	bd10      	pop	{r4, pc}
20025fd6:	bf00      	nop
20025fd8:	2004d114 	.word	0x2004d114
20025fdc:	2004d17c 	.word	0x2004d17c
20025fe0:	2004d1e4 	.word	0x2004d1e4

20025fe4 <global_stdio_init.part.0>:
20025fe4:	4b0c      	ldr	r3, [pc, #48]	@ (20026018 <global_stdio_init.part.0+0x34>)
20025fe6:	2104      	movs	r1, #4
20025fe8:	4a0c      	ldr	r2, [pc, #48]	@ (2002601c <global_stdio_init.part.0+0x38>)
20025fea:	480d      	ldr	r0, [pc, #52]	@ (20026020 <global_stdio_init.part.0+0x3c>)
20025fec:	b510      	push	{r4, lr}
20025fee:	601a      	str	r2, [r3, #0]
20025ff0:	2200      	movs	r2, #0
20025ff2:	f7ff ff95 	bl	20025f20 <std>
20025ff6:	4b0a      	ldr	r3, [pc, #40]	@ (20026020 <global_stdio_init.part.0+0x3c>)
20025ff8:	2201      	movs	r2, #1
20025ffa:	2109      	movs	r1, #9
20025ffc:	461c      	mov	r4, r3
20025ffe:	f103 0068 	add.w	r0, r3, #104	@ 0x68
20026002:	f7ff ff8d 	bl	20025f20 <std>
20026006:	2202      	movs	r2, #2
20026008:	f104 00d0 	add.w	r0, r4, #208	@ 0xd0
2002600c:	2112      	movs	r1, #18
2002600e:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
20026012:	f7ff bf85 	b.w	20025f20 <std>
20026016:	bf00      	nop
20026018:	2004d24c 	.word	0x2004d24c
2002601c:	20025f8d 	.word	0x20025f8d
20026020:	2004d114 	.word	0x2004d114

20026024 <__sfp_lock_acquire>:
20026024:	4801      	ldr	r0, [pc, #4]	@ (2002602c <__sfp_lock_acquire+0x8>)
20026026:	f000 b9f4 	b.w	20026412 <__retarget_lock_acquire_recursive>
2002602a:	bf00      	nop
2002602c:	2004d255 	.word	0x2004d255

20026030 <__sfp_lock_release>:
20026030:	4801      	ldr	r0, [pc, #4]	@ (20026038 <__sfp_lock_release+0x8>)
20026032:	f000 b9ef 	b.w	20026414 <__retarget_lock_release_recursive>
20026036:	bf00      	nop
20026038:	2004d255 	.word	0x2004d255

2002603c <__sinit>:
2002603c:	b510      	push	{r4, lr}
2002603e:	4604      	mov	r4, r0
20026040:	f7ff fff0 	bl	20026024 <__sfp_lock_acquire>
20026044:	6a23      	ldr	r3, [r4, #32]
20026046:	b11b      	cbz	r3, 20026050 <__sinit+0x14>
20026048:	e8bd 4010 	ldmia.w	sp!, {r4, lr}
2002604c:	f7ff bff0 	b.w	20026030 <__sfp_lock_release>
20026050:	4b04      	ldr	r3, [pc, #16]	@ (20026064 <__sinit+0x28>)
20026052:	6223      	str	r3, [r4, #32]
20026054:	4b04      	ldr	r3, [pc, #16]	@ (20026068 <__sinit+0x2c>)
20026056:	681b      	ldr	r3, [r3, #0]
20026058:	2b00      	cmp	r3, #0
2002605a:	d1f5      	bne.n	20026048 <__sinit+0xc>
2002605c:	f7ff ffc2 	bl	20025fe4 <global_stdio_init.part.0>
20026060:	e7f2      	b.n	20026048 <__sinit+0xc>
20026062:	bf00      	nop
20026064:	20025fa5 	.word	0x20025fa5
20026068:	2004d24c 	.word	0x2004d24c

2002606c <_fwalk_sglue>:
2002606c:	e92d 43f8 	stmdb	sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
20026070:	4607      	mov	r7, r0
20026072:	4688      	mov	r8, r1
20026074:	4614      	mov	r4, r2
20026076:	2600      	movs	r6, #0
20026078:	e9d4 9501 	ldrd	r9, r5, [r4, #4]
2002607c:	f1b9 0901 	subs.w	r9, r9, #1
20026080:	d505      	bpl.n	2002608e <_fwalk_sglue+0x22>
20026082:	6824      	ldr	r4, [r4, #0]
20026084:	2c00      	cmp	r4, #0
20026086:	d1f7      	bne.n	20026078 <_fwalk_sglue+0xc>
20026088:	4630      	mov	r0, r6
2002608a:	e8bd 83f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
2002608e:	89ab      	ldrh	r3, [r5, #12]
20026090:	2b01      	cmp	r3, #1
20026092:	d907      	bls.n	200260a4 <_fwalk_sglue+0x38>
20026094:	f9b5 300e 	ldrsh.w	r3, [r5, #14]
20026098:	3301      	adds	r3, #1
2002609a:	d003      	beq.n	200260a4 <_fwalk_sglue+0x38>
2002609c:	4629      	mov	r1, r5
2002609e:	4638      	mov	r0, r7
200260a0:	47c0      	blx	r8
200260a2:	4306      	orrs	r6, r0
200260a4:	3568      	adds	r5, #104	@ 0x68
200260a6:	e7e9      	b.n	2002607c <_fwalk_sglue+0x10>

200260a8 <iprintf>:
200260a8:	b40f      	push	{r0, r1, r2, r3}
200260aa:	b507      	push	{r0, r1, r2, lr}
200260ac:	4906      	ldr	r1, [pc, #24]	@ (200260c8 <iprintf+0x20>)
200260ae:	ab04      	add	r3, sp, #16
200260b0:	6808      	ldr	r0, [r1, #0]
200260b2:	f853 2b04 	ldr.w	r2, [r3], #4
200260b6:	6881      	ldr	r1, [r0, #8]
200260b8:	9301      	str	r3, [sp, #4]
200260ba:	f000 fa3b 	bl	20026534 <_vfiprintf_r>
200260be:	b003      	add	sp, #12
200260c0:	f85d eb04 	ldr.w	lr, [sp], #4
200260c4:	b004      	add	sp, #16
200260c6:	4770      	bx	lr
200260c8:	200449b0 	.word	0x200449b0

200260cc <_puts_r>:
200260cc:	6a03      	ldr	r3, [r0, #32]
200260ce:	b570      	push	{r4, r5, r6, lr}
200260d0:	4605      	mov	r5, r0
200260d2:	460e      	mov	r6, r1
200260d4:	6884      	ldr	r4, [r0, #8]
200260d6:	b90b      	cbnz	r3, 200260dc <_puts_r+0x10>
200260d8:	f7ff ffb0 	bl	2002603c <__sinit>
200260dc:	6e63      	ldr	r3, [r4, #100]	@ 0x64
200260de:	07db      	lsls	r3, r3, #31
200260e0:	d405      	bmi.n	200260ee <_puts_r+0x22>
200260e2:	89a3      	ldrh	r3, [r4, #12]
200260e4:	0598      	lsls	r0, r3, #22
200260e6:	d402      	bmi.n	200260ee <_puts_r+0x22>
200260e8:	6da0      	ldr	r0, [r4, #88]	@ 0x58
200260ea:	f000 f992 	bl	20026412 <__retarget_lock_acquire_recursive>
200260ee:	89a3      	ldrh	r3, [r4, #12]
200260f0:	0719      	lsls	r1, r3, #28
200260f2:	d502      	bpl.n	200260fa <_puts_r+0x2e>
200260f4:	6923      	ldr	r3, [r4, #16]
200260f6:	2b00      	cmp	r3, #0
200260f8:	d135      	bne.n	20026166 <_puts_r+0x9a>
200260fa:	4621      	mov	r1, r4
200260fc:	4628      	mov	r0, r5
200260fe:	f000 f8c5 	bl	2002628c <__swsetup_r>
20026102:	b380      	cbz	r0, 20026166 <_puts_r+0x9a>
20026104:	f04f 35ff 	mov.w	r5, #4294967295
20026108:	6e63      	ldr	r3, [r4, #100]	@ 0x64
2002610a:	07da      	lsls	r2, r3, #31
2002610c:	d405      	bmi.n	2002611a <_puts_r+0x4e>
2002610e:	89a3      	ldrh	r3, [r4, #12]
20026110:	059b      	lsls	r3, r3, #22
20026112:	d402      	bmi.n	2002611a <_puts_r+0x4e>
20026114:	6da0      	ldr	r0, [r4, #88]	@ 0x58
20026116:	f000 f97d 	bl	20026414 <__retarget_lock_release_recursive>
2002611a:	4628      	mov	r0, r5
2002611c:	bd70      	pop	{r4, r5, r6, pc}
2002611e:	2b00      	cmp	r3, #0
20026120:	da04      	bge.n	2002612c <_puts_r+0x60>
20026122:	69a2      	ldr	r2, [r4, #24]
20026124:	4293      	cmp	r3, r2
20026126:	db17      	blt.n	20026158 <_puts_r+0x8c>
20026128:	290a      	cmp	r1, #10
2002612a:	d015      	beq.n	20026158 <_puts_r+0x8c>
2002612c:	6823      	ldr	r3, [r4, #0]
2002612e:	1c5a      	adds	r2, r3, #1
20026130:	6022      	str	r2, [r4, #0]
20026132:	7019      	strb	r1, [r3, #0]
20026134:	68a3      	ldr	r3, [r4, #8]
20026136:	f816 1f01 	ldrb.w	r1, [r6, #1]!
2002613a:	3b01      	subs	r3, #1
2002613c:	60a3      	str	r3, [r4, #8]
2002613e:	2900      	cmp	r1, #0
20026140:	d1ed      	bne.n	2002611e <_puts_r+0x52>
20026142:	2b00      	cmp	r3, #0
20026144:	da11      	bge.n	2002616a <_puts_r+0x9e>
20026146:	4622      	mov	r2, r4
20026148:	210a      	movs	r1, #10
2002614a:	4628      	mov	r0, r5
2002614c:	f000 f860 	bl	20026210 <__swbuf_r>
20026150:	3001      	adds	r0, #1
20026152:	d0d7      	beq.n	20026104 <_puts_r+0x38>
20026154:	250a      	movs	r5, #10
20026156:	e7d7      	b.n	20026108 <_puts_r+0x3c>
20026158:	4622      	mov	r2, r4
2002615a:	4628      	mov	r0, r5
2002615c:	f000 f858 	bl	20026210 <__swbuf_r>
20026160:	3001      	adds	r0, #1
20026162:	d1e7      	bne.n	20026134 <_puts_r+0x68>
20026164:	e7ce      	b.n	20026104 <_puts_r+0x38>
20026166:	3e01      	subs	r6, #1
20026168:	e7e4      	b.n	20026134 <_puts_r+0x68>
2002616a:	6823      	ldr	r3, [r4, #0]
2002616c:	1c5a      	adds	r2, r3, #1
2002616e:	6022      	str	r2, [r4, #0]
20026170:	220a      	movs	r2, #10
20026172:	701a      	strb	r2, [r3, #0]
20026174:	e7ee      	b.n	20026154 <_puts_r+0x88>
	...

20026178 <puts>:
20026178:	4b02      	ldr	r3, [pc, #8]	@ (20026184 <puts+0xc>)
2002617a:	4601      	mov	r1, r0
2002617c:	6818      	ldr	r0, [r3, #0]
2002617e:	f7ff bfa5 	b.w	200260cc <_puts_r>
20026182:	bf00      	nop
20026184:	200449b0 	.word	0x200449b0

20026188 <__sread>:
20026188:	b510      	push	{r4, lr}
2002618a:	460c      	mov	r4, r1
2002618c:	f9b1 100e 	ldrsh.w	r1, [r1, #14]
20026190:	f000 f90a 	bl	200263a8 <_read_r>
20026194:	2800      	cmp	r0, #0
20026196:	bfab      	itete	ge
20026198:	6d63      	ldrge	r3, [r4, #84]	@ 0x54
2002619a:	89a3      	ldrhlt	r3, [r4, #12]
2002619c:	181b      	addge	r3, r3, r0
2002619e:	f423 5380 	biclt.w	r3, r3, #4096	@ 0x1000
200261a2:	bfac      	ite	ge
200261a4:	6563      	strge	r3, [r4, #84]	@ 0x54
200261a6:	81a3      	strhlt	r3, [r4, #12]
200261a8:	bd10      	pop	{r4, pc}

200261aa <__swrite>:
200261aa:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
200261ae:	461f      	mov	r7, r3
200261b0:	898b      	ldrh	r3, [r1, #12]
200261b2:	4605      	mov	r5, r0
200261b4:	460c      	mov	r4, r1
200261b6:	05db      	lsls	r3, r3, #23
200261b8:	4616      	mov	r6, r2
200261ba:	d505      	bpl.n	200261c8 <__swrite+0x1e>
200261bc:	2302      	movs	r3, #2
200261be:	2200      	movs	r2, #0
200261c0:	f9b1 100e 	ldrsh.w	r1, [r1, #14]
200261c4:	f000 f8de 	bl	20026384 <_lseek_r>
200261c8:	89a3      	ldrh	r3, [r4, #12]
200261ca:	4632      	mov	r2, r6
200261cc:	f9b4 100e 	ldrsh.w	r1, [r4, #14]
200261d0:	4628      	mov	r0, r5
200261d2:	f423 5380 	bic.w	r3, r3, #4096	@ 0x1000
200261d6:	81a3      	strh	r3, [r4, #12]
200261d8:	463b      	mov	r3, r7
200261da:	e8bd 41f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, lr}
200261de:	f000 b905 	b.w	200263ec <_write_r>

200261e2 <__sseek>:
200261e2:	b510      	push	{r4, lr}
200261e4:	460c      	mov	r4, r1
200261e6:	f9b1 100e 	ldrsh.w	r1, [r1, #14]
200261ea:	f000 f8cb 	bl	20026384 <_lseek_r>
200261ee:	1c42      	adds	r2, r0, #1
200261f0:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
200261f4:	bf15      	itete	ne
200261f6:	6560      	strne	r0, [r4, #84]	@ 0x54
200261f8:	f423 5380 	biceq.w	r3, r3, #4096	@ 0x1000
200261fc:	f443 5380 	orrne.w	r3, r3, #4096	@ 0x1000
20026200:	81a3      	strheq	r3, [r4, #12]
20026202:	bf18      	it	ne
20026204:	81a3      	strhne	r3, [r4, #12]
20026206:	bd10      	pop	{r4, pc}

20026208 <__sclose>:
20026208:	f9b1 100e 	ldrsh.w	r1, [r1, #14]
2002620c:	f000 b8aa 	b.w	20026364 <_close_r>

20026210 <__swbuf_r>:
20026210:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20026212:	460e      	mov	r6, r1
20026214:	4614      	mov	r4, r2
20026216:	4605      	mov	r5, r0
20026218:	b118      	cbz	r0, 20026222 <__swbuf_r+0x12>
2002621a:	6a03      	ldr	r3, [r0, #32]
2002621c:	b90b      	cbnz	r3, 20026222 <__swbuf_r+0x12>
2002621e:	f7ff ff0d 	bl	2002603c <__sinit>
20026222:	69a3      	ldr	r3, [r4, #24]
20026224:	60a3      	str	r3, [r4, #8]
20026226:	89a3      	ldrh	r3, [r4, #12]
20026228:	071a      	lsls	r2, r3, #28
2002622a:	d501      	bpl.n	20026230 <__swbuf_r+0x20>
2002622c:	6923      	ldr	r3, [r4, #16]
2002622e:	b943      	cbnz	r3, 20026242 <__swbuf_r+0x32>
20026230:	4621      	mov	r1, r4
20026232:	4628      	mov	r0, r5
20026234:	f000 f82a 	bl	2002628c <__swsetup_r>
20026238:	b118      	cbz	r0, 20026242 <__swbuf_r+0x32>
2002623a:	f04f 37ff 	mov.w	r7, #4294967295
2002623e:	4638      	mov	r0, r7
20026240:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
20026242:	6823      	ldr	r3, [r4, #0]
20026244:	b2f6      	uxtb	r6, r6
20026246:	6922      	ldr	r2, [r4, #16]
20026248:	4637      	mov	r7, r6
2002624a:	1a98      	subs	r0, r3, r2
2002624c:	6963      	ldr	r3, [r4, #20]
2002624e:	4283      	cmp	r3, r0
20026250:	dc05      	bgt.n	2002625e <__swbuf_r+0x4e>
20026252:	4621      	mov	r1, r4
20026254:	4628      	mov	r0, r5
20026256:	f7ff fe3b 	bl	20025ed0 <_fflush_r>
2002625a:	2800      	cmp	r0, #0
2002625c:	d1ed      	bne.n	2002623a <__swbuf_r+0x2a>
2002625e:	68a3      	ldr	r3, [r4, #8]
20026260:	3b01      	subs	r3, #1
20026262:	60a3      	str	r3, [r4, #8]
20026264:	6823      	ldr	r3, [r4, #0]
20026266:	1c5a      	adds	r2, r3, #1
20026268:	6022      	str	r2, [r4, #0]
2002626a:	701e      	strb	r6, [r3, #0]
2002626c:	1c43      	adds	r3, r0, #1
2002626e:	6962      	ldr	r2, [r4, #20]
20026270:	429a      	cmp	r2, r3
20026272:	d004      	beq.n	2002627e <__swbuf_r+0x6e>
20026274:	89a3      	ldrh	r3, [r4, #12]
20026276:	07db      	lsls	r3, r3, #31
20026278:	d5e1      	bpl.n	2002623e <__swbuf_r+0x2e>
2002627a:	2e0a      	cmp	r6, #10
2002627c:	d1df      	bne.n	2002623e <__swbuf_r+0x2e>
2002627e:	4621      	mov	r1, r4
20026280:	4628      	mov	r0, r5
20026282:	f7ff fe25 	bl	20025ed0 <_fflush_r>
20026286:	2800      	cmp	r0, #0
20026288:	d0d9      	beq.n	2002623e <__swbuf_r+0x2e>
2002628a:	e7d6      	b.n	2002623a <__swbuf_r+0x2a>

2002628c <__swsetup_r>:
2002628c:	b538      	push	{r3, r4, r5, lr}
2002628e:	4b28      	ldr	r3, [pc, #160]	@ (20026330 <__swsetup_r+0xa4>)
20026290:	4605      	mov	r5, r0
20026292:	460c      	mov	r4, r1
20026294:	6818      	ldr	r0, [r3, #0]
20026296:	b118      	cbz	r0, 200262a0 <__swsetup_r+0x14>
20026298:	6a03      	ldr	r3, [r0, #32]
2002629a:	b90b      	cbnz	r3, 200262a0 <__swsetup_r+0x14>
2002629c:	f7ff fece 	bl	2002603c <__sinit>
200262a0:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
200262a4:	071a      	lsls	r2, r3, #28
200262a6:	d421      	bmi.n	200262ec <__swsetup_r+0x60>
200262a8:	06d8      	lsls	r0, r3, #27
200262aa:	d407      	bmi.n	200262bc <__swsetup_r+0x30>
200262ac:	2209      	movs	r2, #9
200262ae:	602a      	str	r2, [r5, #0]
200262b0:	f043 0340 	orr.w	r3, r3, #64	@ 0x40
200262b4:	f04f 30ff 	mov.w	r0, #4294967295
200262b8:	81a3      	strh	r3, [r4, #12]
200262ba:	e030      	b.n	2002631e <__swsetup_r+0x92>
200262bc:	0759      	lsls	r1, r3, #29
200262be:	d512      	bpl.n	200262e6 <__swsetup_r+0x5a>
200262c0:	6b61      	ldr	r1, [r4, #52]	@ 0x34
200262c2:	b141      	cbz	r1, 200262d6 <__swsetup_r+0x4a>
200262c4:	f104 0344 	add.w	r3, r4, #68	@ 0x44
200262c8:	4299      	cmp	r1, r3
200262ca:	d002      	beq.n	200262d2 <__swsetup_r+0x46>
200262cc:	4628      	mov	r0, r5
200262ce:	f000 f8bd 	bl	2002644c <_free_r>
200262d2:	2300      	movs	r3, #0
200262d4:	6363      	str	r3, [r4, #52]	@ 0x34
200262d6:	2200      	movs	r2, #0
200262d8:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
200262dc:	6062      	str	r2, [r4, #4]
200262de:	f023 0324 	bic.w	r3, r3, #36	@ 0x24
200262e2:	6922      	ldr	r2, [r4, #16]
200262e4:	6022      	str	r2, [r4, #0]
200262e6:	f043 0308 	orr.w	r3, r3, #8
200262ea:	81a3      	strh	r3, [r4, #12]
200262ec:	6922      	ldr	r2, [r4, #16]
200262ee:	b93a      	cbnz	r2, 20026300 <__swsetup_r+0x74>
200262f0:	059a      	lsls	r2, r3, #22
200262f2:	d501      	bpl.n	200262f8 <__swsetup_r+0x6c>
200262f4:	0618      	lsls	r0, r3, #24
200262f6:	d503      	bpl.n	20026300 <__swsetup_r+0x74>
200262f8:	4621      	mov	r1, r4
200262fa:	4628      	mov	r0, r5
200262fc:	f000 fbe8 	bl	20026ad0 <__smakebuf_r>
20026300:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
20026304:	f013 0201 	ands.w	r2, r3, #1
20026308:	d00a      	beq.n	20026320 <__swsetup_r+0x94>
2002630a:	2200      	movs	r2, #0
2002630c:	60a2      	str	r2, [r4, #8]
2002630e:	6962      	ldr	r2, [r4, #20]
20026310:	4252      	negs	r2, r2
20026312:	61a2      	str	r2, [r4, #24]
20026314:	6922      	ldr	r2, [r4, #16]
20026316:	b942      	cbnz	r2, 2002632a <__swsetup_r+0x9e>
20026318:	f013 0080 	ands.w	r0, r3, #128	@ 0x80
2002631c:	d1c8      	bne.n	200262b0 <__swsetup_r+0x24>
2002631e:	bd38      	pop	{r3, r4, r5, pc}
20026320:	0799      	lsls	r1, r3, #30
20026322:	bf58      	it	pl
20026324:	6962      	ldrpl	r2, [r4, #20]
20026326:	60a2      	str	r2, [r4, #8]
20026328:	e7f4      	b.n	20026314 <__swsetup_r+0x88>
2002632a:	2000      	movs	r0, #0
2002632c:	e7f7      	b.n	2002631e <__swsetup_r+0x92>
2002632e:	bf00      	nop
20026330:	200449b0 	.word	0x200449b0

20026334 <memcmp>:
20026334:	3901      	subs	r1, #1
20026336:	4402      	add	r2, r0
20026338:	b510      	push	{r4, lr}
2002633a:	4290      	cmp	r0, r2
2002633c:	d101      	bne.n	20026342 <memcmp+0xe>
2002633e:	2000      	movs	r0, #0
20026340:	e005      	b.n	2002634e <memcmp+0x1a>
20026342:	7803      	ldrb	r3, [r0, #0]
20026344:	f811 4f01 	ldrb.w	r4, [r1, #1]!
20026348:	42a3      	cmp	r3, r4
2002634a:	d001      	beq.n	20026350 <memcmp+0x1c>
2002634c:	1b18      	subs	r0, r3, r4
2002634e:	bd10      	pop	{r4, pc}
20026350:	3001      	adds	r0, #1
20026352:	e7f2      	b.n	2002633a <memcmp+0x6>

20026354 <memset>:
20026354:	4402      	add	r2, r0
20026356:	4603      	mov	r3, r0
20026358:	4293      	cmp	r3, r2
2002635a:	d100      	bne.n	2002635e <memset+0xa>
2002635c:	4770      	bx	lr
2002635e:	f803 1b01 	strb.w	r1, [r3], #1
20026362:	e7f9      	b.n	20026358 <memset+0x4>

20026364 <_close_r>:
20026364:	b538      	push	{r3, r4, r5, lr}
20026366:	2300      	movs	r3, #0
20026368:	4d05      	ldr	r5, [pc, #20]	@ (20026380 <_close_r+0x1c>)
2002636a:	4604      	mov	r4, r0
2002636c:	4608      	mov	r0, r1
2002636e:	602b      	str	r3, [r5, #0]
20026370:	f7fb f9c2 	bl	200216f8 <_close>
20026374:	1c43      	adds	r3, r0, #1
20026376:	d102      	bne.n	2002637e <_close_r+0x1a>
20026378:	682b      	ldr	r3, [r5, #0]
2002637a:	b103      	cbz	r3, 2002637e <_close_r+0x1a>
2002637c:	6023      	str	r3, [r4, #0]
2002637e:	bd38      	pop	{r3, r4, r5, pc}
20026380:	2004d250 	.word	0x2004d250

20026384 <_lseek_r>:
20026384:	b538      	push	{r3, r4, r5, lr}
20026386:	4604      	mov	r4, r0
20026388:	4d06      	ldr	r5, [pc, #24]	@ (200263a4 <_lseek_r+0x20>)
2002638a:	4608      	mov	r0, r1
2002638c:	4611      	mov	r1, r2
2002638e:	2200      	movs	r2, #0
20026390:	602a      	str	r2, [r5, #0]
20026392:	461a      	mov	r2, r3
20026394:	f7fb f9b3 	bl	200216fe <_lseek>
20026398:	1c43      	adds	r3, r0, #1
2002639a:	d102      	bne.n	200263a2 <_lseek_r+0x1e>
2002639c:	682b      	ldr	r3, [r5, #0]
2002639e:	b103      	cbz	r3, 200263a2 <_lseek_r+0x1e>
200263a0:	6023      	str	r3, [r4, #0]
200263a2:	bd38      	pop	{r3, r4, r5, pc}
200263a4:	2004d250 	.word	0x2004d250

200263a8 <_read_r>:
200263a8:	b538      	push	{r3, r4, r5, lr}
200263aa:	4604      	mov	r4, r0
200263ac:	4d06      	ldr	r5, [pc, #24]	@ (200263c8 <_read_r+0x20>)
200263ae:	4608      	mov	r0, r1
200263b0:	4611      	mov	r1, r2
200263b2:	2200      	movs	r2, #0
200263b4:	602a      	str	r2, [r5, #0]
200263b6:	461a      	mov	r2, r3
200263b8:	f7fb f9a4 	bl	20021704 <_read>
200263bc:	1c43      	adds	r3, r0, #1
200263be:	d102      	bne.n	200263c6 <_read_r+0x1e>
200263c0:	682b      	ldr	r3, [r5, #0]
200263c2:	b103      	cbz	r3, 200263c6 <_read_r+0x1e>
200263c4:	6023      	str	r3, [r4, #0]
200263c6:	bd38      	pop	{r3, r4, r5, pc}
200263c8:	2004d250 	.word	0x2004d250

200263cc <_sbrk_r>:
200263cc:	b538      	push	{r3, r4, r5, lr}
200263ce:	2300      	movs	r3, #0
200263d0:	4d05      	ldr	r5, [pc, #20]	@ (200263e8 <_sbrk_r+0x1c>)
200263d2:	4604      	mov	r4, r0
200263d4:	4608      	mov	r0, r1
200263d6:	602b      	str	r3, [r5, #0]
200263d8:	f000 fbd6 	bl	20026b88 <_sbrk>
200263dc:	1c43      	adds	r3, r0, #1
200263de:	d102      	bne.n	200263e6 <_sbrk_r+0x1a>
200263e0:	682b      	ldr	r3, [r5, #0]
200263e2:	b103      	cbz	r3, 200263e6 <_sbrk_r+0x1a>
200263e4:	6023      	str	r3, [r4, #0]
200263e6:	bd38      	pop	{r3, r4, r5, pc}
200263e8:	2004d250 	.word	0x2004d250

200263ec <_write_r>:
200263ec:	b538      	push	{r3, r4, r5, lr}
200263ee:	4604      	mov	r4, r0
200263f0:	4d06      	ldr	r5, [pc, #24]	@ (2002640c <_write_r+0x20>)
200263f2:	4608      	mov	r0, r1
200263f4:	4611      	mov	r1, r2
200263f6:	2200      	movs	r2, #0
200263f8:	602a      	str	r2, [r5, #0]
200263fa:	461a      	mov	r2, r3
200263fc:	f7fa fd5e 	bl	20020ebc <_write>
20026400:	1c43      	adds	r3, r0, #1
20026402:	d102      	bne.n	2002640a <_write_r+0x1e>
20026404:	682b      	ldr	r3, [r5, #0]
20026406:	b103      	cbz	r3, 2002640a <_write_r+0x1e>
20026408:	6023      	str	r3, [r4, #0]
2002640a:	bd38      	pop	{r3, r4, r5, pc}
2002640c:	2004d250 	.word	0x2004d250

20026410 <__retarget_lock_init_recursive>:
20026410:	4770      	bx	lr

20026412 <__retarget_lock_acquire_recursive>:
20026412:	4770      	bx	lr

20026414 <__retarget_lock_release_recursive>:
20026414:	4770      	bx	lr

20026416 <memchr>:
20026416:	b2c9      	uxtb	r1, r1
20026418:	4603      	mov	r3, r0
2002641a:	4402      	add	r2, r0
2002641c:	b510      	push	{r4, lr}
2002641e:	4293      	cmp	r3, r2
20026420:	4618      	mov	r0, r3
20026422:	d101      	bne.n	20026428 <memchr+0x12>
20026424:	2000      	movs	r0, #0
20026426:	e003      	b.n	20026430 <memchr+0x1a>
20026428:	7804      	ldrb	r4, [r0, #0]
2002642a:	3301      	adds	r3, #1
2002642c:	428c      	cmp	r4, r1
2002642e:	d1f6      	bne.n	2002641e <memchr+0x8>
20026430:	bd10      	pop	{r4, pc}

20026432 <memcpy>:
20026432:	440a      	add	r2, r1
20026434:	1e43      	subs	r3, r0, #1
20026436:	4291      	cmp	r1, r2
20026438:	d100      	bne.n	2002643c <memcpy+0xa>
2002643a:	4770      	bx	lr
2002643c:	b510      	push	{r4, lr}
2002643e:	f811 4b01 	ldrb.w	r4, [r1], #1
20026442:	4291      	cmp	r1, r2
20026444:	f803 4f01 	strb.w	r4, [r3, #1]!
20026448:	d1f9      	bne.n	2002643e <memcpy+0xc>
2002644a:	bd10      	pop	{r4, pc}

2002644c <_free_r>:
2002644c:	b538      	push	{r3, r4, r5, lr}
2002644e:	4605      	mov	r5, r0
20026450:	2900      	cmp	r1, #0
20026452:	d041      	beq.n	200264d8 <_free_r+0x8c>
20026454:	f851 3c04 	ldr.w	r3, [r1, #-4]
20026458:	1f0c      	subs	r4, r1, #4
2002645a:	2b00      	cmp	r3, #0
2002645c:	bfb8      	it	lt
2002645e:	18e4      	addlt	r4, r4, r3
20026460:	f7ff fcaa 	bl	20025db8 <__malloc_lock>
20026464:	4a1d      	ldr	r2, [pc, #116]	@ (200264dc <_free_r+0x90>)
20026466:	6813      	ldr	r3, [r2, #0]
20026468:	b933      	cbnz	r3, 20026478 <_free_r+0x2c>
2002646a:	6063      	str	r3, [r4, #4]
2002646c:	6014      	str	r4, [r2, #0]
2002646e:	4628      	mov	r0, r5
20026470:	e8bd 4038 	ldmia.w	sp!, {r3, r4, r5, lr}
20026474:	f7ff bca6 	b.w	20025dc4 <__malloc_unlock>
20026478:	42a3      	cmp	r3, r4
2002647a:	d908      	bls.n	2002648e <_free_r+0x42>
2002647c:	6820      	ldr	r0, [r4, #0]
2002647e:	1821      	adds	r1, r4, r0
20026480:	428b      	cmp	r3, r1
20026482:	bf01      	itttt	eq
20026484:	6819      	ldreq	r1, [r3, #0]
20026486:	685b      	ldreq	r3, [r3, #4]
20026488:	1809      	addeq	r1, r1, r0
2002648a:	6021      	streq	r1, [r4, #0]
2002648c:	e7ed      	b.n	2002646a <_free_r+0x1e>
2002648e:	461a      	mov	r2, r3
20026490:	685b      	ldr	r3, [r3, #4]
20026492:	b10b      	cbz	r3, 20026498 <_free_r+0x4c>
20026494:	42a3      	cmp	r3, r4
20026496:	d9fa      	bls.n	2002648e <_free_r+0x42>
20026498:	6811      	ldr	r1, [r2, #0]
2002649a:	1850      	adds	r0, r2, r1
2002649c:	42a0      	cmp	r0, r4
2002649e:	d10b      	bne.n	200264b8 <_free_r+0x6c>
200264a0:	6820      	ldr	r0, [r4, #0]
200264a2:	4401      	add	r1, r0
200264a4:	1850      	adds	r0, r2, r1
200264a6:	6011      	str	r1, [r2, #0]
200264a8:	4283      	cmp	r3, r0
200264aa:	d1e0      	bne.n	2002646e <_free_r+0x22>
200264ac:	6818      	ldr	r0, [r3, #0]
200264ae:	685b      	ldr	r3, [r3, #4]
200264b0:	4408      	add	r0, r1
200264b2:	6053      	str	r3, [r2, #4]
200264b4:	6010      	str	r0, [r2, #0]
200264b6:	e7da      	b.n	2002646e <_free_r+0x22>
200264b8:	d902      	bls.n	200264c0 <_free_r+0x74>
200264ba:	230c      	movs	r3, #12
200264bc:	602b      	str	r3, [r5, #0]
200264be:	e7d6      	b.n	2002646e <_free_r+0x22>
200264c0:	6820      	ldr	r0, [r4, #0]
200264c2:	1821      	adds	r1, r4, r0
200264c4:	428b      	cmp	r3, r1
200264c6:	bf02      	ittt	eq
200264c8:	6819      	ldreq	r1, [r3, #0]
200264ca:	685b      	ldreq	r3, [r3, #4]
200264cc:	1809      	addeq	r1, r1, r0
200264ce:	6063      	str	r3, [r4, #4]
200264d0:	bf08      	it	eq
200264d2:	6021      	streq	r1, [r4, #0]
200264d4:	6054      	str	r4, [r2, #4]
200264d6:	e7ca      	b.n	2002646e <_free_r+0x22>
200264d8:	bd38      	pop	{r3, r4, r5, pc}
200264da:	bf00      	nop
200264dc:	2004d110 	.word	0x2004d110

200264e0 <__sfputc_r>:
200264e0:	6893      	ldr	r3, [r2, #8]
200264e2:	3b01      	subs	r3, #1
200264e4:	2b00      	cmp	r3, #0
200264e6:	b410      	push	{r4}
200264e8:	6093      	str	r3, [r2, #8]
200264ea:	da08      	bge.n	200264fe <__sfputc_r+0x1e>
200264ec:	6994      	ldr	r4, [r2, #24]
200264ee:	42a3      	cmp	r3, r4
200264f0:	db01      	blt.n	200264f6 <__sfputc_r+0x16>
200264f2:	290a      	cmp	r1, #10
200264f4:	d103      	bne.n	200264fe <__sfputc_r+0x1e>
200264f6:	f85d 4b04 	ldr.w	r4, [sp], #4
200264fa:	f7ff be89 	b.w	20026210 <__swbuf_r>
200264fe:	6813      	ldr	r3, [r2, #0]
20026500:	1c58      	adds	r0, r3, #1
20026502:	6010      	str	r0, [r2, #0]
20026504:	4608      	mov	r0, r1
20026506:	7019      	strb	r1, [r3, #0]
20026508:	f85d 4b04 	ldr.w	r4, [sp], #4
2002650c:	4770      	bx	lr

2002650e <__sfputs_r>:
2002650e:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20026510:	4606      	mov	r6, r0
20026512:	460f      	mov	r7, r1
20026514:	4614      	mov	r4, r2
20026516:	18d5      	adds	r5, r2, r3
20026518:	42ac      	cmp	r4, r5
2002651a:	d101      	bne.n	20026520 <__sfputs_r+0x12>
2002651c:	2000      	movs	r0, #0
2002651e:	e007      	b.n	20026530 <__sfputs_r+0x22>
20026520:	463a      	mov	r2, r7
20026522:	f814 1b01 	ldrb.w	r1, [r4], #1
20026526:	4630      	mov	r0, r6
20026528:	f7ff ffda 	bl	200264e0 <__sfputc_r>
2002652c:	1c43      	adds	r3, r0, #1
2002652e:	d1f3      	bne.n	20026518 <__sfputs_r+0xa>
20026530:	bdf8      	pop	{r3, r4, r5, r6, r7, pc}
	...

20026534 <_vfiprintf_r>:
20026534:	e92d 4ff0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}
20026538:	460d      	mov	r5, r1
2002653a:	b09d      	sub	sp, #116	@ 0x74
2002653c:	4614      	mov	r4, r2
2002653e:	4698      	mov	r8, r3
20026540:	4606      	mov	r6, r0
20026542:	b118      	cbz	r0, 2002654c <_vfiprintf_r+0x18>
20026544:	6a03      	ldr	r3, [r0, #32]
20026546:	b90b      	cbnz	r3, 2002654c <_vfiprintf_r+0x18>
20026548:	f7ff fd78 	bl	2002603c <__sinit>
2002654c:	6e6b      	ldr	r3, [r5, #100]	@ 0x64
2002654e:	07d9      	lsls	r1, r3, #31
20026550:	d405      	bmi.n	2002655e <_vfiprintf_r+0x2a>
20026552:	89ab      	ldrh	r3, [r5, #12]
20026554:	059a      	lsls	r2, r3, #22
20026556:	d402      	bmi.n	2002655e <_vfiprintf_r+0x2a>
20026558:	6da8      	ldr	r0, [r5, #88]	@ 0x58
2002655a:	f7ff ff5a 	bl	20026412 <__retarget_lock_acquire_recursive>
2002655e:	89ab      	ldrh	r3, [r5, #12]
20026560:	071b      	lsls	r3, r3, #28
20026562:	d501      	bpl.n	20026568 <_vfiprintf_r+0x34>
20026564:	692b      	ldr	r3, [r5, #16]
20026566:	b99b      	cbnz	r3, 20026590 <_vfiprintf_r+0x5c>
20026568:	4629      	mov	r1, r5
2002656a:	4630      	mov	r0, r6
2002656c:	f7ff fe8e 	bl	2002628c <__swsetup_r>
20026570:	b170      	cbz	r0, 20026590 <_vfiprintf_r+0x5c>
20026572:	6e6b      	ldr	r3, [r5, #100]	@ 0x64
20026574:	07dc      	lsls	r4, r3, #31
20026576:	d504      	bpl.n	20026582 <_vfiprintf_r+0x4e>
20026578:	f04f 30ff 	mov.w	r0, #4294967295
2002657c:	b01d      	add	sp, #116	@ 0x74
2002657e:	e8bd 8ff0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}
20026582:	89ab      	ldrh	r3, [r5, #12]
20026584:	0598      	lsls	r0, r3, #22
20026586:	d4f7      	bmi.n	20026578 <_vfiprintf_r+0x44>
20026588:	6da8      	ldr	r0, [r5, #88]	@ 0x58
2002658a:	f7ff ff43 	bl	20026414 <__retarget_lock_release_recursive>
2002658e:	e7f3      	b.n	20026578 <_vfiprintf_r+0x44>
20026590:	2300      	movs	r3, #0
20026592:	f8cd 800c 	str.w	r8, [sp, #12]
20026596:	f04f 0901 	mov.w	r9, #1
2002659a:	f8df 81b4 	ldr.w	r8, [pc, #436]	@ 20026750 <_vfiprintf_r+0x21c>
2002659e:	9309      	str	r3, [sp, #36]	@ 0x24
200265a0:	2320      	movs	r3, #32
200265a2:	f88d 3029 	strb.w	r3, [sp, #41]	@ 0x29
200265a6:	2330      	movs	r3, #48	@ 0x30
200265a8:	f88d 302a 	strb.w	r3, [sp, #42]	@ 0x2a
200265ac:	4623      	mov	r3, r4
200265ae:	469a      	mov	sl, r3
200265b0:	f813 2b01 	ldrb.w	r2, [r3], #1
200265b4:	b10a      	cbz	r2, 200265ba <_vfiprintf_r+0x86>
200265b6:	2a25      	cmp	r2, #37	@ 0x25
200265b8:	d1f9      	bne.n	200265ae <_vfiprintf_r+0x7a>
200265ba:	ebba 0b04 	subs.w	fp, sl, r4
200265be:	d00b      	beq.n	200265d8 <_vfiprintf_r+0xa4>
200265c0:	465b      	mov	r3, fp
200265c2:	4622      	mov	r2, r4
200265c4:	4629      	mov	r1, r5
200265c6:	4630      	mov	r0, r6
200265c8:	f7ff ffa1 	bl	2002650e <__sfputs_r>
200265cc:	3001      	adds	r0, #1
200265ce:	f000 80a7 	beq.w	20026720 <_vfiprintf_r+0x1ec>
200265d2:	9a09      	ldr	r2, [sp, #36]	@ 0x24
200265d4:	445a      	add	r2, fp
200265d6:	9209      	str	r2, [sp, #36]	@ 0x24
200265d8:	f89a 3000 	ldrb.w	r3, [sl]
200265dc:	2b00      	cmp	r3, #0
200265de:	f000 809f 	beq.w	20026720 <_vfiprintf_r+0x1ec>
200265e2:	2300      	movs	r3, #0
200265e4:	f04f 32ff 	mov.w	r2, #4294967295
200265e8:	f10a 0a01 	add.w	sl, sl, #1
200265ec:	9304      	str	r3, [sp, #16]
200265ee:	9307      	str	r3, [sp, #28]
200265f0:	f88d 3053 	strb.w	r3, [sp, #83]	@ 0x53
200265f4:	931a      	str	r3, [sp, #104]	@ 0x68
200265f6:	e9cd 2305 	strd	r2, r3, [sp, #20]
200265fa:	4654      	mov	r4, sl
200265fc:	2205      	movs	r2, #5
200265fe:	4854      	ldr	r0, [pc, #336]	@ (20026750 <_vfiprintf_r+0x21c>)
20026600:	f814 1b01 	ldrb.w	r1, [r4], #1
20026604:	f7ff ff07 	bl	20026416 <memchr>
20026608:	9a04      	ldr	r2, [sp, #16]
2002660a:	b9d8      	cbnz	r0, 20026644 <_vfiprintf_r+0x110>
2002660c:	06d1      	lsls	r1, r2, #27
2002660e:	bf44      	itt	mi
20026610:	2320      	movmi	r3, #32
20026612:	f88d 3053 	strbmi.w	r3, [sp, #83]	@ 0x53
20026616:	0713      	lsls	r3, r2, #28
20026618:	bf44      	itt	mi
2002661a:	232b      	movmi	r3, #43	@ 0x2b
2002661c:	f88d 3053 	strbmi.w	r3, [sp, #83]	@ 0x53
20026620:	f89a 3000 	ldrb.w	r3, [sl]
20026624:	2b2a      	cmp	r3, #42	@ 0x2a
20026626:	d015      	beq.n	20026654 <_vfiprintf_r+0x120>
20026628:	9a07      	ldr	r2, [sp, #28]
2002662a:	4654      	mov	r4, sl
2002662c:	2000      	movs	r0, #0
2002662e:	f04f 0c0a 	mov.w	ip, #10
20026632:	4621      	mov	r1, r4
20026634:	f811 3b01 	ldrb.w	r3, [r1], #1
20026638:	3b30      	subs	r3, #48	@ 0x30
2002663a:	2b09      	cmp	r3, #9
2002663c:	d94b      	bls.n	200266d6 <_vfiprintf_r+0x1a2>
2002663e:	b1b0      	cbz	r0, 2002666e <_vfiprintf_r+0x13a>
20026640:	9207      	str	r2, [sp, #28]
20026642:	e014      	b.n	2002666e <_vfiprintf_r+0x13a>
20026644:	eba0 0308 	sub.w	r3, r0, r8
20026648:	46a2      	mov	sl, r4
2002664a:	fa09 f303 	lsl.w	r3, r9, r3
2002664e:	4313      	orrs	r3, r2
20026650:	9304      	str	r3, [sp, #16]
20026652:	e7d2      	b.n	200265fa <_vfiprintf_r+0xc6>
20026654:	9b03      	ldr	r3, [sp, #12]
20026656:	1d19      	adds	r1, r3, #4
20026658:	681b      	ldr	r3, [r3, #0]
2002665a:	2b00      	cmp	r3, #0
2002665c:	9103      	str	r1, [sp, #12]
2002665e:	bfbb      	ittet	lt
20026660:	425b      	neglt	r3, r3
20026662:	f042 0202 	orrlt.w	r2, r2, #2
20026666:	9307      	strge	r3, [sp, #28]
20026668:	9307      	strlt	r3, [sp, #28]
2002666a:	bfb8      	it	lt
2002666c:	9204      	strlt	r2, [sp, #16]
2002666e:	7823      	ldrb	r3, [r4, #0]
20026670:	2b2e      	cmp	r3, #46	@ 0x2e
20026672:	d10a      	bne.n	2002668a <_vfiprintf_r+0x156>
20026674:	7863      	ldrb	r3, [r4, #1]
20026676:	2b2a      	cmp	r3, #42	@ 0x2a
20026678:	d132      	bne.n	200266e0 <_vfiprintf_r+0x1ac>
2002667a:	9b03      	ldr	r3, [sp, #12]
2002667c:	3402      	adds	r4, #2
2002667e:	1d1a      	adds	r2, r3, #4
20026680:	681b      	ldr	r3, [r3, #0]
20026682:	ea43 73e3 	orr.w	r3, r3, r3, asr #31
20026686:	9203      	str	r2, [sp, #12]
20026688:	9305      	str	r3, [sp, #20]
2002668a:	f8df a0d4 	ldr.w	sl, [pc, #212]	@ 20026760 <_vfiprintf_r+0x22c>
2002668e:	2203      	movs	r2, #3
20026690:	7821      	ldrb	r1, [r4, #0]
20026692:	4650      	mov	r0, sl
20026694:	f7ff febf 	bl	20026416 <memchr>
20026698:	b138      	cbz	r0, 200266aa <_vfiprintf_r+0x176>
2002669a:	eba0 000a 	sub.w	r0, r0, sl
2002669e:	2240      	movs	r2, #64	@ 0x40
200266a0:	9b04      	ldr	r3, [sp, #16]
200266a2:	3401      	adds	r4, #1
200266a4:	4082      	lsls	r2, r0
200266a6:	4313      	orrs	r3, r2
200266a8:	9304      	str	r3, [sp, #16]
200266aa:	f814 1b01 	ldrb.w	r1, [r4], #1
200266ae:	2206      	movs	r2, #6
200266b0:	4828      	ldr	r0, [pc, #160]	@ (20026754 <_vfiprintf_r+0x220>)
200266b2:	f88d 1028 	strb.w	r1, [sp, #40]	@ 0x28
200266b6:	f7ff feae 	bl	20026416 <memchr>
200266ba:	2800      	cmp	r0, #0
200266bc:	d03f      	beq.n	2002673e <_vfiprintf_r+0x20a>
200266be:	4b26      	ldr	r3, [pc, #152]	@ (20026758 <_vfiprintf_r+0x224>)
200266c0:	bb1b      	cbnz	r3, 2002670a <_vfiprintf_r+0x1d6>
200266c2:	9b03      	ldr	r3, [sp, #12]
200266c4:	3307      	adds	r3, #7
200266c6:	f023 0307 	bic.w	r3, r3, #7
200266ca:	3308      	adds	r3, #8
200266cc:	9303      	str	r3, [sp, #12]
200266ce:	9b09      	ldr	r3, [sp, #36]	@ 0x24
200266d0:	443b      	add	r3, r7
200266d2:	9309      	str	r3, [sp, #36]	@ 0x24
200266d4:	e76a      	b.n	200265ac <_vfiprintf_r+0x78>
200266d6:	fb0c 3202 	mla	r2, ip, r2, r3
200266da:	460c      	mov	r4, r1
200266dc:	2001      	movs	r0, #1
200266de:	e7a8      	b.n	20026632 <_vfiprintf_r+0xfe>
200266e0:	2300      	movs	r3, #0
200266e2:	3401      	adds	r4, #1
200266e4:	f04f 0c0a 	mov.w	ip, #10
200266e8:	4619      	mov	r1, r3
200266ea:	9305      	str	r3, [sp, #20]
200266ec:	4620      	mov	r0, r4
200266ee:	f810 2b01 	ldrb.w	r2, [r0], #1
200266f2:	3a30      	subs	r2, #48	@ 0x30
200266f4:	2a09      	cmp	r2, #9
200266f6:	d903      	bls.n	20026700 <_vfiprintf_r+0x1cc>
200266f8:	2b00      	cmp	r3, #0
200266fa:	d0c6      	beq.n	2002668a <_vfiprintf_r+0x156>
200266fc:	9105      	str	r1, [sp, #20]
200266fe:	e7c4      	b.n	2002668a <_vfiprintf_r+0x156>
20026700:	fb0c 2101 	mla	r1, ip, r1, r2
20026704:	4604      	mov	r4, r0
20026706:	2301      	movs	r3, #1
20026708:	e7f0      	b.n	200266ec <_vfiprintf_r+0x1b8>
2002670a:	ab03      	add	r3, sp, #12
2002670c:	462a      	mov	r2, r5
2002670e:	a904      	add	r1, sp, #16
20026710:	4630      	mov	r0, r6
20026712:	9300      	str	r3, [sp, #0]
20026714:	4b11      	ldr	r3, [pc, #68]	@ (2002675c <_vfiprintf_r+0x228>)
20026716:	f3af 8000 	nop.w
2002671a:	4607      	mov	r7, r0
2002671c:	1c78      	adds	r0, r7, #1
2002671e:	d1d6      	bne.n	200266ce <_vfiprintf_r+0x19a>
20026720:	6e6b      	ldr	r3, [r5, #100]	@ 0x64
20026722:	07d9      	lsls	r1, r3, #31
20026724:	d405      	bmi.n	20026732 <_vfiprintf_r+0x1fe>
20026726:	89ab      	ldrh	r3, [r5, #12]
20026728:	059a      	lsls	r2, r3, #22
2002672a:	d402      	bmi.n	20026732 <_vfiprintf_r+0x1fe>
2002672c:	6da8      	ldr	r0, [r5, #88]	@ 0x58
2002672e:	f7ff fe71 	bl	20026414 <__retarget_lock_release_recursive>
20026732:	89ab      	ldrh	r3, [r5, #12]
20026734:	065b      	lsls	r3, r3, #25
20026736:	f53f af1f 	bmi.w	20026578 <_vfiprintf_r+0x44>
2002673a:	9809      	ldr	r0, [sp, #36]	@ 0x24
2002673c:	e71e      	b.n	2002657c <_vfiprintf_r+0x48>
2002673e:	ab03      	add	r3, sp, #12
20026740:	462a      	mov	r2, r5
20026742:	a904      	add	r1, sp, #16
20026744:	4630      	mov	r0, r6
20026746:	9300      	str	r3, [sp, #0]
20026748:	4b04      	ldr	r3, [pc, #16]	@ (2002675c <_vfiprintf_r+0x228>)
2002674a:	f000 f87d 	bl	20026848 <_printf_i>
2002674e:	e7e4      	b.n	2002671a <_vfiprintf_r+0x1e6>
20026750:	2002717c 	.word	0x2002717c
20026754:	20027186 	.word	0x20027186
20026758:	00000000 	.word	0x00000000
2002675c:	2002650f 	.word	0x2002650f
20026760:	20027182 	.word	0x20027182

20026764 <_printf_common>:
20026764:	e92d 47f0 	stmdb	sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
20026768:	4616      	mov	r6, r2
2002676a:	4698      	mov	r8, r3
2002676c:	688a      	ldr	r2, [r1, #8]
2002676e:	4607      	mov	r7, r0
20026770:	690b      	ldr	r3, [r1, #16]
20026772:	460c      	mov	r4, r1
20026774:	f8dd 9020 	ldr.w	r9, [sp, #32]
20026778:	4293      	cmp	r3, r2
2002677a:	bfb8      	it	lt
2002677c:	4613      	movlt	r3, r2
2002677e:	6033      	str	r3, [r6, #0]
20026780:	f891 2043 	ldrb.w	r2, [r1, #67]	@ 0x43
20026784:	b10a      	cbz	r2, 2002678a <_printf_common+0x26>
20026786:	3301      	adds	r3, #1
20026788:	6033      	str	r3, [r6, #0]
2002678a:	6823      	ldr	r3, [r4, #0]
2002678c:	0699      	lsls	r1, r3, #26
2002678e:	bf42      	ittt	mi
20026790:	6833      	ldrmi	r3, [r6, #0]
20026792:	3302      	addmi	r3, #2
20026794:	6033      	strmi	r3, [r6, #0]
20026796:	6825      	ldr	r5, [r4, #0]
20026798:	f015 0506 	ands.w	r5, r5, #6
2002679c:	d106      	bne.n	200267ac <_printf_common+0x48>
2002679e:	f104 0a19 	add.w	sl, r4, #25
200267a2:	68e3      	ldr	r3, [r4, #12]
200267a4:	6832      	ldr	r2, [r6, #0]
200267a6:	1a9b      	subs	r3, r3, r2
200267a8:	42ab      	cmp	r3, r5
200267aa:	dc2b      	bgt.n	20026804 <_printf_common+0xa0>
200267ac:	f894 3043 	ldrb.w	r3, [r4, #67]	@ 0x43
200267b0:	6822      	ldr	r2, [r4, #0]
200267b2:	3b00      	subs	r3, #0
200267b4:	bf18      	it	ne
200267b6:	2301      	movne	r3, #1
200267b8:	0692      	lsls	r2, r2, #26
200267ba:	d430      	bmi.n	2002681e <_printf_common+0xba>
200267bc:	f104 0243 	add.w	r2, r4, #67	@ 0x43
200267c0:	4641      	mov	r1, r8
200267c2:	4638      	mov	r0, r7
200267c4:	47c8      	blx	r9
200267c6:	3001      	adds	r0, #1
200267c8:	d023      	beq.n	20026812 <_printf_common+0xae>
200267ca:	6823      	ldr	r3, [r4, #0]
200267cc:	341a      	adds	r4, #26
200267ce:	f854 2c0a 	ldr.w	r2, [r4, #-10]
200267d2:	f003 0306 	and.w	r3, r3, #6
200267d6:	2b04      	cmp	r3, #4
200267d8:	bf0a      	itet	eq
200267da:	f854 5c0e 	ldreq.w	r5, [r4, #-14]
200267de:	2500      	movne	r5, #0
200267e0:	6833      	ldreq	r3, [r6, #0]
200267e2:	f04f 0600 	mov.w	r6, #0
200267e6:	bf08      	it	eq
200267e8:	1aed      	subeq	r5, r5, r3
200267ea:	f854 3c12 	ldr.w	r3, [r4, #-18]
200267ee:	bf08      	it	eq
200267f0:	ea25 75e5 	biceq.w	r5, r5, r5, asr #31
200267f4:	4293      	cmp	r3, r2
200267f6:	bfc4      	itt	gt
200267f8:	1a9b      	subgt	r3, r3, r2
200267fa:	18ed      	addgt	r5, r5, r3
200267fc:	42b5      	cmp	r5, r6
200267fe:	d11a      	bne.n	20026836 <_printf_common+0xd2>
20026800:	2000      	movs	r0, #0
20026802:	e008      	b.n	20026816 <_printf_common+0xb2>
20026804:	2301      	movs	r3, #1
20026806:	4652      	mov	r2, sl
20026808:	4641      	mov	r1, r8
2002680a:	4638      	mov	r0, r7
2002680c:	47c8      	blx	r9
2002680e:	3001      	adds	r0, #1
20026810:	d103      	bne.n	2002681a <_printf_common+0xb6>
20026812:	f04f 30ff 	mov.w	r0, #4294967295
20026816:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
2002681a:	3501      	adds	r5, #1
2002681c:	e7c1      	b.n	200267a2 <_printf_common+0x3e>
2002681e:	18e1      	adds	r1, r4, r3
20026820:	1c5a      	adds	r2, r3, #1
20026822:	2030      	movs	r0, #48	@ 0x30
20026824:	3302      	adds	r3, #2
20026826:	4422      	add	r2, r4
20026828:	f881 0043 	strb.w	r0, [r1, #67]	@ 0x43
2002682c:	f894 1045 	ldrb.w	r1, [r4, #69]	@ 0x45
20026830:	f882 1043 	strb.w	r1, [r2, #67]	@ 0x43
20026834:	e7c2      	b.n	200267bc <_printf_common+0x58>
20026836:	2301      	movs	r3, #1
20026838:	4622      	mov	r2, r4
2002683a:	4641      	mov	r1, r8
2002683c:	4638      	mov	r0, r7
2002683e:	47c8      	blx	r9
20026840:	3001      	adds	r0, #1
20026842:	d0e6      	beq.n	20026812 <_printf_common+0xae>
20026844:	3601      	adds	r6, #1
20026846:	e7d9      	b.n	200267fc <_printf_common+0x98>

20026848 <_printf_i>:
20026848:	e92d 47ff 	stmdb	sp!, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, sl, lr}
2002684c:	7e0f      	ldrb	r7, [r1, #24]
2002684e:	4691      	mov	r9, r2
20026850:	4680      	mov	r8, r0
20026852:	460c      	mov	r4, r1
20026854:	2f78      	cmp	r7, #120	@ 0x78
20026856:	469a      	mov	sl, r3
20026858:	9e0c      	ldr	r6, [sp, #48]	@ 0x30
2002685a:	f101 0243 	add.w	r2, r1, #67	@ 0x43
2002685e:	d807      	bhi.n	20026870 <_printf_i+0x28>
20026860:	2f62      	cmp	r7, #98	@ 0x62
20026862:	d80a      	bhi.n	2002687a <_printf_i+0x32>
20026864:	2f00      	cmp	r7, #0
20026866:	f000 80d2 	beq.w	20026a0e <_printf_i+0x1c6>
2002686a:	2f58      	cmp	r7, #88	@ 0x58
2002686c:	f000 80b7 	beq.w	200269de <_printf_i+0x196>
20026870:	f104 0642 	add.w	r6, r4, #66	@ 0x42
20026874:	f884 7042 	strb.w	r7, [r4, #66]	@ 0x42
20026878:	e03a      	b.n	200268f0 <_printf_i+0xa8>
2002687a:	f1a7 0363 	sub.w	r3, r7, #99	@ 0x63
2002687e:	2b15      	cmp	r3, #21
20026880:	d8f6      	bhi.n	20026870 <_printf_i+0x28>
20026882:	a101      	add	r1, pc, #4	@ (adr r1, 20026888 <_printf_i+0x40>)
20026884:	f851 f023 	ldr.w	pc, [r1, r3, lsl #2]
20026888:	200268e1 	.word	0x200268e1
2002688c:	200268f5 	.word	0x200268f5
20026890:	20026871 	.word	0x20026871
20026894:	20026871 	.word	0x20026871
20026898:	20026871 	.word	0x20026871
2002689c:	20026871 	.word	0x20026871
200268a0:	200268f5 	.word	0x200268f5
200268a4:	20026871 	.word	0x20026871
200268a8:	20026871 	.word	0x20026871
200268ac:	20026871 	.word	0x20026871
200268b0:	20026871 	.word	0x20026871
200268b4:	200269f5 	.word	0x200269f5
200268b8:	2002691f 	.word	0x2002691f
200268bc:	200269ab 	.word	0x200269ab
200268c0:	20026871 	.word	0x20026871
200268c4:	20026871 	.word	0x20026871
200268c8:	20026a17 	.word	0x20026a17
200268cc:	20026871 	.word	0x20026871
200268d0:	2002691f 	.word	0x2002691f
200268d4:	20026871 	.word	0x20026871
200268d8:	20026871 	.word	0x20026871
200268dc:	200269b3 	.word	0x200269b3
200268e0:	6833      	ldr	r3, [r6, #0]
200268e2:	1d1a      	adds	r2, r3, #4
200268e4:	681b      	ldr	r3, [r3, #0]
200268e6:	6032      	str	r2, [r6, #0]
200268e8:	f104 0642 	add.w	r6, r4, #66	@ 0x42
200268ec:	f884 3042 	strb.w	r3, [r4, #66]	@ 0x42
200268f0:	2301      	movs	r3, #1
200268f2:	e09d      	b.n	20026a30 <_printf_i+0x1e8>
200268f4:	6833      	ldr	r3, [r6, #0]
200268f6:	6820      	ldr	r0, [r4, #0]
200268f8:	1d19      	adds	r1, r3, #4
200268fa:	6031      	str	r1, [r6, #0]
200268fc:	0606      	lsls	r6, r0, #24
200268fe:	d501      	bpl.n	20026904 <_printf_i+0xbc>
20026900:	681d      	ldr	r5, [r3, #0]
20026902:	e003      	b.n	2002690c <_printf_i+0xc4>
20026904:	0645      	lsls	r5, r0, #25
20026906:	d5fb      	bpl.n	20026900 <_printf_i+0xb8>
20026908:	f9b3 5000 	ldrsh.w	r5, [r3]
2002690c:	2d00      	cmp	r5, #0
2002690e:	da03      	bge.n	20026918 <_printf_i+0xd0>
20026910:	232d      	movs	r3, #45	@ 0x2d
20026912:	426d      	negs	r5, r5
20026914:	f884 3043 	strb.w	r3, [r4, #67]	@ 0x43
20026918:	4859      	ldr	r0, [pc, #356]	@ (20026a80 <_printf_i+0x238>)
2002691a:	230a      	movs	r3, #10
2002691c:	e010      	b.n	20026940 <_printf_i+0xf8>
2002691e:	6821      	ldr	r1, [r4, #0]
20026920:	6833      	ldr	r3, [r6, #0]
20026922:	0608      	lsls	r0, r1, #24
20026924:	f853 5b04 	ldr.w	r5, [r3], #4
20026928:	d402      	bmi.n	20026930 <_printf_i+0xe8>
2002692a:	0649      	lsls	r1, r1, #25
2002692c:	bf48      	it	mi
2002692e:	b2ad      	uxthmi	r5, r5
20026930:	2f6f      	cmp	r7, #111	@ 0x6f
20026932:	4853      	ldr	r0, [pc, #332]	@ (20026a80 <_printf_i+0x238>)
20026934:	6033      	str	r3, [r6, #0]
20026936:	d159      	bne.n	200269ec <_printf_i+0x1a4>
20026938:	2308      	movs	r3, #8
2002693a:	2100      	movs	r1, #0
2002693c:	f884 1043 	strb.w	r1, [r4, #67]	@ 0x43
20026940:	6866      	ldr	r6, [r4, #4]
20026942:	2e00      	cmp	r6, #0
20026944:	60a6      	str	r6, [r4, #8]
20026946:	db05      	blt.n	20026954 <_printf_i+0x10c>
20026948:	6821      	ldr	r1, [r4, #0]
2002694a:	432e      	orrs	r6, r5
2002694c:	f021 0104 	bic.w	r1, r1, #4
20026950:	6021      	str	r1, [r4, #0]
20026952:	d04d      	beq.n	200269f0 <_printf_i+0x1a8>
20026954:	4616      	mov	r6, r2
20026956:	fbb5 f1f3 	udiv	r1, r5, r3
2002695a:	fb03 5711 	mls	r7, r3, r1, r5
2002695e:	5dc7      	ldrb	r7, [r0, r7]
20026960:	f806 7d01 	strb.w	r7, [r6, #-1]!
20026964:	462f      	mov	r7, r5
20026966:	460d      	mov	r5, r1
20026968:	42bb      	cmp	r3, r7
2002696a:	d9f4      	bls.n	20026956 <_printf_i+0x10e>
2002696c:	2b08      	cmp	r3, #8
2002696e:	d10b      	bne.n	20026988 <_printf_i+0x140>
20026970:	6823      	ldr	r3, [r4, #0]
20026972:	07df      	lsls	r7, r3, #31
20026974:	d508      	bpl.n	20026988 <_printf_i+0x140>
20026976:	6923      	ldr	r3, [r4, #16]
20026978:	6861      	ldr	r1, [r4, #4]
2002697a:	4299      	cmp	r1, r3
2002697c:	bfde      	ittt	le
2002697e:	2330      	movle	r3, #48	@ 0x30
20026980:	f806 3c01 	strble.w	r3, [r6, #-1]
20026984:	f106 36ff 	addle.w	r6, r6, #4294967295
20026988:	1b92      	subs	r2, r2, r6
2002698a:	6122      	str	r2, [r4, #16]
2002698c:	464b      	mov	r3, r9
2002698e:	aa03      	add	r2, sp, #12
20026990:	4621      	mov	r1, r4
20026992:	4640      	mov	r0, r8
20026994:	f8cd a000 	str.w	sl, [sp]
20026998:	f7ff fee4 	bl	20026764 <_printf_common>
2002699c:	3001      	adds	r0, #1
2002699e:	d14c      	bne.n	20026a3a <_printf_i+0x1f2>
200269a0:	f04f 30ff 	mov.w	r0, #4294967295
200269a4:	b004      	add	sp, #16
200269a6:	e8bd 87f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, r9, sl, pc}
200269aa:	6823      	ldr	r3, [r4, #0]
200269ac:	f043 0320 	orr.w	r3, r3, #32
200269b0:	6023      	str	r3, [r4, #0]
200269b2:	2778      	movs	r7, #120	@ 0x78
200269b4:	4833      	ldr	r0, [pc, #204]	@ (20026a84 <_printf_i+0x23c>)
200269b6:	6823      	ldr	r3, [r4, #0]
200269b8:	f884 7045 	strb.w	r7, [r4, #69]	@ 0x45
200269bc:	061f      	lsls	r7, r3, #24
200269be:	6831      	ldr	r1, [r6, #0]
200269c0:	f851 5b04 	ldr.w	r5, [r1], #4
200269c4:	d402      	bmi.n	200269cc <_printf_i+0x184>
200269c6:	065f      	lsls	r7, r3, #25
200269c8:	bf48      	it	mi
200269ca:	b2ad      	uxthmi	r5, r5
200269cc:	6031      	str	r1, [r6, #0]
200269ce:	07d9      	lsls	r1, r3, #31
200269d0:	bf44      	itt	mi
200269d2:	f043 0320 	orrmi.w	r3, r3, #32
200269d6:	6023      	strmi	r3, [r4, #0]
200269d8:	b11d      	cbz	r5, 200269e2 <_printf_i+0x19a>
200269da:	2310      	movs	r3, #16
200269dc:	e7ad      	b.n	2002693a <_printf_i+0xf2>
200269de:	4828      	ldr	r0, [pc, #160]	@ (20026a80 <_printf_i+0x238>)
200269e0:	e7e9      	b.n	200269b6 <_printf_i+0x16e>
200269e2:	6823      	ldr	r3, [r4, #0]
200269e4:	f023 0320 	bic.w	r3, r3, #32
200269e8:	6023      	str	r3, [r4, #0]
200269ea:	e7f6      	b.n	200269da <_printf_i+0x192>
200269ec:	230a      	movs	r3, #10
200269ee:	e7a4      	b.n	2002693a <_printf_i+0xf2>
200269f0:	4616      	mov	r6, r2
200269f2:	e7bb      	b.n	2002696c <_printf_i+0x124>
200269f4:	6833      	ldr	r3, [r6, #0]
200269f6:	6825      	ldr	r5, [r4, #0]
200269f8:	1d18      	adds	r0, r3, #4
200269fa:	6961      	ldr	r1, [r4, #20]
200269fc:	6030      	str	r0, [r6, #0]
200269fe:	062e      	lsls	r6, r5, #24
20026a00:	681b      	ldr	r3, [r3, #0]
20026a02:	d501      	bpl.n	20026a08 <_printf_i+0x1c0>
20026a04:	6019      	str	r1, [r3, #0]
20026a06:	e002      	b.n	20026a0e <_printf_i+0x1c6>
20026a08:	0668      	lsls	r0, r5, #25
20026a0a:	d5fb      	bpl.n	20026a04 <_printf_i+0x1bc>
20026a0c:	8019      	strh	r1, [r3, #0]
20026a0e:	2300      	movs	r3, #0
20026a10:	4616      	mov	r6, r2
20026a12:	6123      	str	r3, [r4, #16]
20026a14:	e7ba      	b.n	2002698c <_printf_i+0x144>
20026a16:	6833      	ldr	r3, [r6, #0]
20026a18:	2100      	movs	r1, #0
20026a1a:	1d1a      	adds	r2, r3, #4
20026a1c:	6032      	str	r2, [r6, #0]
20026a1e:	681e      	ldr	r6, [r3, #0]
20026a20:	6862      	ldr	r2, [r4, #4]
20026a22:	4630      	mov	r0, r6
20026a24:	f7ff fcf7 	bl	20026416 <memchr>
20026a28:	b108      	cbz	r0, 20026a2e <_printf_i+0x1e6>
20026a2a:	1b80      	subs	r0, r0, r6
20026a2c:	6060      	str	r0, [r4, #4]
20026a2e:	6863      	ldr	r3, [r4, #4]
20026a30:	6123      	str	r3, [r4, #16]
20026a32:	2300      	movs	r3, #0
20026a34:	f884 3043 	strb.w	r3, [r4, #67]	@ 0x43
20026a38:	e7a8      	b.n	2002698c <_printf_i+0x144>
20026a3a:	6923      	ldr	r3, [r4, #16]
20026a3c:	4632      	mov	r2, r6
20026a3e:	4649      	mov	r1, r9
20026a40:	4640      	mov	r0, r8
20026a42:	47d0      	blx	sl
20026a44:	3001      	adds	r0, #1
20026a46:	d0ab      	beq.n	200269a0 <_printf_i+0x158>
20026a48:	6823      	ldr	r3, [r4, #0]
20026a4a:	079b      	lsls	r3, r3, #30
20026a4c:	d413      	bmi.n	20026a76 <_printf_i+0x22e>
20026a4e:	68e0      	ldr	r0, [r4, #12]
20026a50:	9b03      	ldr	r3, [sp, #12]
20026a52:	4298      	cmp	r0, r3
20026a54:	bfb8      	it	lt
20026a56:	4618      	movlt	r0, r3
20026a58:	e7a4      	b.n	200269a4 <_printf_i+0x15c>
20026a5a:	2301      	movs	r3, #1
20026a5c:	4632      	mov	r2, r6
20026a5e:	4649      	mov	r1, r9
20026a60:	4640      	mov	r0, r8
20026a62:	47d0      	blx	sl
20026a64:	3001      	adds	r0, #1
20026a66:	d09b      	beq.n	200269a0 <_printf_i+0x158>
20026a68:	3501      	adds	r5, #1
20026a6a:	68e3      	ldr	r3, [r4, #12]
20026a6c:	9903      	ldr	r1, [sp, #12]
20026a6e:	1a5b      	subs	r3, r3, r1
20026a70:	42ab      	cmp	r3, r5
20026a72:	dcf2      	bgt.n	20026a5a <_printf_i+0x212>
20026a74:	e7eb      	b.n	20026a4e <_printf_i+0x206>
20026a76:	2500      	movs	r5, #0
20026a78:	f104 0619 	add.w	r6, r4, #25
20026a7c:	e7f5      	b.n	20026a6a <_printf_i+0x222>
20026a7e:	bf00      	nop
20026a80:	2002718d 	.word	0x2002718d
20026a84:	2002719e 	.word	0x2002719e

20026a88 <__swhatbuf_r>:
20026a88:	b570      	push	{r4, r5, r6, lr}
20026a8a:	460c      	mov	r4, r1
20026a8c:	f9b1 100e 	ldrsh.w	r1, [r1, #14]
20026a90:	b096      	sub	sp, #88	@ 0x58
20026a92:	4615      	mov	r5, r2
20026a94:	2900      	cmp	r1, #0
20026a96:	461e      	mov	r6, r3
20026a98:	da0a      	bge.n	20026ab0 <__swhatbuf_r+0x28>
20026a9a:	89a1      	ldrh	r1, [r4, #12]
20026a9c:	f011 0180 	ands.w	r1, r1, #128	@ 0x80
20026aa0:	d113      	bne.n	20026aca <__swhatbuf_r+0x42>
20026aa2:	f44f 6280 	mov.w	r2, #1024	@ 0x400
20026aa6:	2000      	movs	r0, #0
20026aa8:	6031      	str	r1, [r6, #0]
20026aaa:	602a      	str	r2, [r5, #0]
20026aac:	b016      	add	sp, #88	@ 0x58
20026aae:	bd70      	pop	{r4, r5, r6, pc}
20026ab0:	466a      	mov	r2, sp
20026ab2:	f000 f847 	bl	20026b44 <_fstat_r>
20026ab6:	2800      	cmp	r0, #0
20026ab8:	dbef      	blt.n	20026a9a <__swhatbuf_r+0x12>
20026aba:	9901      	ldr	r1, [sp, #4]
20026abc:	f401 4170 	and.w	r1, r1, #61440	@ 0xf000
20026ac0:	f5a1 5300 	sub.w	r3, r1, #8192	@ 0x2000
20026ac4:	4259      	negs	r1, r3
20026ac6:	4159      	adcs	r1, r3
20026ac8:	e7eb      	b.n	20026aa2 <__swhatbuf_r+0x1a>
20026aca:	2100      	movs	r1, #0
20026acc:	2240      	movs	r2, #64	@ 0x40
20026ace:	e7ea      	b.n	20026aa6 <__swhatbuf_r+0x1e>

20026ad0 <__smakebuf_r>:
20026ad0:	898b      	ldrh	r3, [r1, #12]
20026ad2:	b573      	push	{r0, r1, r4, r5, r6, lr}
20026ad4:	079e      	lsls	r6, r3, #30
20026ad6:	4605      	mov	r5, r0
20026ad8:	460c      	mov	r4, r1
20026ada:	d507      	bpl.n	20026aec <__smakebuf_r+0x1c>
20026adc:	f104 0347 	add.w	r3, r4, #71	@ 0x47
20026ae0:	6023      	str	r3, [r4, #0]
20026ae2:	6123      	str	r3, [r4, #16]
20026ae4:	2301      	movs	r3, #1
20026ae6:	6163      	str	r3, [r4, #20]
20026ae8:	b002      	add	sp, #8
20026aea:	bd70      	pop	{r4, r5, r6, pc}
20026aec:	ab01      	add	r3, sp, #4
20026aee:	466a      	mov	r2, sp
20026af0:	f7ff ffca 	bl	20026a88 <__swhatbuf_r>
20026af4:	9e00      	ldr	r6, [sp, #0]
20026af6:	4628      	mov	r0, r5
20026af8:	4631      	mov	r1, r6
20026afa:	f7ff f8dd 	bl	20025cb8 <_malloc_r>
20026afe:	f9b4 300c 	ldrsh.w	r3, [r4, #12]
20026b02:	b938      	cbnz	r0, 20026b14 <__smakebuf_r+0x44>
20026b04:	059a      	lsls	r2, r3, #22
20026b06:	d4ef      	bmi.n	20026ae8 <__smakebuf_r+0x18>
20026b08:	f023 0303 	bic.w	r3, r3, #3
20026b0c:	f043 0302 	orr.w	r3, r3, #2
20026b10:	81a3      	strh	r3, [r4, #12]
20026b12:	e7e3      	b.n	20026adc <__smakebuf_r+0xc>
20026b14:	f043 0380 	orr.w	r3, r3, #128	@ 0x80
20026b18:	6020      	str	r0, [r4, #0]
20026b1a:	81a3      	strh	r3, [r4, #12]
20026b1c:	9b01      	ldr	r3, [sp, #4]
20026b1e:	e9c4 0604 	strd	r0, r6, [r4, #16]
20026b22:	2b00      	cmp	r3, #0
20026b24:	d0e0      	beq.n	20026ae8 <__smakebuf_r+0x18>
20026b26:	f9b4 100e 	ldrsh.w	r1, [r4, #14]
20026b2a:	4628      	mov	r0, r5
20026b2c:	f000 f81c 	bl	20026b68 <_isatty_r>
20026b30:	2800      	cmp	r0, #0
20026b32:	d0d9      	beq.n	20026ae8 <__smakebuf_r+0x18>
20026b34:	89a3      	ldrh	r3, [r4, #12]
20026b36:	f023 0303 	bic.w	r3, r3, #3
20026b3a:	f043 0301 	orr.w	r3, r3, #1
20026b3e:	81a3      	strh	r3, [r4, #12]
20026b40:	e7d2      	b.n	20026ae8 <__smakebuf_r+0x18>
	...

20026b44 <_fstat_r>:
20026b44:	b538      	push	{r3, r4, r5, lr}
20026b46:	2300      	movs	r3, #0
20026b48:	4d06      	ldr	r5, [pc, #24]	@ (20026b64 <_fstat_r+0x20>)
20026b4a:	4604      	mov	r4, r0
20026b4c:	4608      	mov	r0, r1
20026b4e:	4611      	mov	r1, r2
20026b50:	602b      	str	r3, [r5, #0]
20026b52:	f7fa fdd9 	bl	20021708 <_fstat>
20026b56:	1c43      	adds	r3, r0, #1
20026b58:	d102      	bne.n	20026b60 <_fstat_r+0x1c>
20026b5a:	682b      	ldr	r3, [r5, #0]
20026b5c:	b103      	cbz	r3, 20026b60 <_fstat_r+0x1c>
20026b5e:	6023      	str	r3, [r4, #0]
20026b60:	bd38      	pop	{r3, r4, r5, pc}
20026b62:	bf00      	nop
20026b64:	2004d250 	.word	0x2004d250

20026b68 <_isatty_r>:
20026b68:	b538      	push	{r3, r4, r5, lr}
20026b6a:	2300      	movs	r3, #0
20026b6c:	4d05      	ldr	r5, [pc, #20]	@ (20026b84 <_isatty_r+0x1c>)
20026b6e:	4604      	mov	r4, r0
20026b70:	4608      	mov	r0, r1
20026b72:	602b      	str	r3, [r5, #0]
20026b74:	f7fa fdca 	bl	2002170c <_isatty>
20026b78:	1c43      	adds	r3, r0, #1
20026b7a:	d102      	bne.n	20026b82 <_isatty_r+0x1a>
20026b7c:	682b      	ldr	r3, [r5, #0]
20026b7e:	b103      	cbz	r3, 20026b82 <_isatty_r+0x1a>
20026b80:	6023      	str	r3, [r4, #0]
20026b82:	bd38      	pop	{r3, r4, r5, pc}
20026b84:	2004d250 	.word	0x2004d250

20026b88 <_sbrk>:
20026b88:	4a05      	ldr	r2, [pc, #20]	@ (20026ba0 <_sbrk+0x18>)
20026b8a:	4603      	mov	r3, r0
20026b8c:	6810      	ldr	r0, [r2, #0]
20026b8e:	b110      	cbz	r0, 20026b96 <_sbrk+0xe>
20026b90:	4403      	add	r3, r0
20026b92:	6013      	str	r3, [r2, #0]
20026b94:	4770      	bx	lr
20026b96:	4803      	ldr	r0, [pc, #12]	@ (20026ba4 <_sbrk+0x1c>)
20026b98:	4403      	add	r3, r0
20026b9a:	6013      	str	r3, [r2, #0]
20026b9c:	4770      	bx	lr
20026b9e:	bf00      	nop
20026ba0:	2004d258 	.word	0x2004d258
20026ba4:	20042000 	.word	0x20042000
20026ba8:	61766e69 	.word	0x61766e69
20026bac:	2064696c 	.word	0x2064696c
20026bb0:	746f6f62 	.word	0x746f6f62
20026bb4:	76656420 	.word	0x76656420
20026bb8:	00656369 	.word	0x00656369
20026bbc:	693a4c42 	.word	0x693a4c42
20026bc0:	6c61766e 	.word	0x6c61766e
20026bc4:	66206469 	.word	0x66206469
20026bc8:	20626174 	.word	0x20626174
20026bcc:	6967616d 	.word	0x6967616d
20026bd0:	72662063 	.word	0x72662063
20026bd4:	64206d6f 	.word	0x64206d6f
20026bd8:	63697665 	.word	0x63697665
20026bdc:	64253a65 	.word	0x64253a65
20026be0:	4c42000a 	.word	0x4c42000a
20026be4:	6f6f623a 	.word	0x6f6f623a
20026be8:	65642074 	.word	0x65642074
20026bec:	65636976 	.word	0x65636976
20026bf0:	696e6920 	.word	0x696e6920
20026bf4:	61662074 	.word	0x61662074
20026bf8:	66206c69 	.word	0x66206c69
20026bfc:	3a6d6f72 	.word	0x3a6d6f72
20026c00:	000a6425 	.word	0x000a6425
20026c04:	444c425b 	.word	0x444c425b
20026c08:	205d4742 	.word	0x205d4742
20026c0c:	746f6f62 	.word	0x746f6f62
20026c10:	616d695f 	.word	0x616d695f
20026c14:	5f736567 	.word	0x5f736567
20026c18:	706c6568 	.word	0x706c6568
20026c1c:	746e6520 	.word	0x746e6520
20026c20:	202c7265 	.word	0x202c7265
20026c24:	6967616d 	.word	0x6967616d
20026c28:	30253d63 	.word	0x30253d63
20026c2c:	65207838 	.word	0x65207838
20026c30:	63657078 	.word	0x63657078
20026c34:	30253d74 	.word	0x30253d74
20026c38:	202c7838 	.word	0x202c7838
20026c3c:	5f676663 	.word	0x5f676663
20026c40:	72646461 	.word	0x72646461
20026c44:	3830253d 	.word	0x3830253d
20026c48:	62202c78 	.word	0x62202c78
20026c4c:	64746f6f 	.word	0x64746f6f
20026c50:	253d7665 	.word	0x253d7665
20026c54:	5b000a64 	.word	0x5b000a64
20026c58:	42444c42 	.word	0x42444c42
20026c5c:	70205d47 	.word	0x70205d47
20026c60:	6d617273 	.word	0x6d617273
20026c64:	696e6920 	.word	0x696e6920
20026c68:	00646574 	.word	0x00646574
20026c6c:	444c425b 	.word	0x444c425b
20026c70:	205d4742 	.word	0x205d4742
20026c74:	64616f6c 	.word	0x64616f6c
20026c78:	54584520 	.word	0x54584520
20026c7c:	63612832 	.word	0x63612832
20026c80:	20297570 	.word	0x20297570
20026c84:	3d6e656c 	.word	0x3d6e656c
20026c88:	78383025 	.word	0x78383025
20026c8c:	425b000a 	.word	0x425b000a
20026c90:	4742444c 	.word	0x4742444c
20026c94:	5845205d 	.word	0x5845205d
20026c98:	64203254 	.word	0x64203254
20026c9c:	00656e6f 	.word	0x00656e6f
20026ca0:	444c425b 	.word	0x444c425b
20026ca4:	205d4742 	.word	0x205d4742
20026ca8:	746f6f62 	.word	0x746f6f62
20026cac:	50434820 	.word	0x50434820
20026cb0:	6c662055 	.word	0x6c662055
20026cb4:	5f687361 	.word	0x5f687361
20026cb8:	253d6469 	.word	0x253d6469
20026cbc:	6d692064 	.word	0x6d692064
20026cc0:	70253d67 	.word	0x70253d67
20026cc4:	425b000a 	.word	0x425b000a
20026cc8:	4742444c 	.word	0x4742444c
20026ccc:	4348205d 	.word	0x4348205d
20026cd0:	69205550 	.word	0x69205550
20026cd4:	6920676d 	.word	0x6920676d
20026cd8:	4e552073 	.word	0x4e552073
20026cdc:	54494e49 	.word	0x54494e49
20026ce0:	6f6e202c 	.word	0x6f6e202c
20026ce4:	6d756a20 	.word	0x6d756a20
20026ce8:	6c002170 	.word	0x6c002170
20026cec:	2064616f 	.word	0x2064616f
20026cf0:	6b6e6162 	.word	0x6b6e6162
20026cf4:	61662030 	.word	0x61662030
20026cf8:	00736c69 	.word	0x00736c69
20026cfc:	67616d69 	.word	0x67616d69
20026d00:	69732065 	.word	0x69732065
20026d04:	74616e67 	.word	0x74616e67
20026d08:	20657275 	.word	0x20657275
20026d0c:	69726576 	.word	0x69726576
20026d10:	61636966 	.word	0x61636966
20026d14:	6e6f6974 	.word	0x6e6f6974
20026d18:	69616620 	.word	0x69616620
20026d1c:	7000736c 	.word	0x7000736c
20026d20:	6d617273 	.word	0x6d617273
20026d24:	73700031 	.word	0x73700031
20026d28:	326d6172 	.word	0x326d6172
20026d2c:	70614d00 	.word	0x70614d00
20026d30:	72726520 	.word	0x72726520
20026d34:	203a726f 	.word	0x203a726f
20026d38:	69676f6c 	.word	0x69676f6c
20026d3c:	64252063 	.word	0x64252063
20026d40:	6870202c 	.word	0x6870202c
20026d44:	64252079 	.word	0x64252079
20026d48:	5245000a 	.word	0x5245000a
20026d4c:	32203a52 	.word	0x32203a52
20026d50:	676f6c20 	.word	0x676f6c20
20026d54:	62206369 	.word	0x62206369
20026d58:	6b636f6c 	.word	0x6b636f6c
20026d5c:	616d2073 	.word	0x616d2073
20026d60:	6f742070 	.word	0x6f742070
20026d64:	6d617320 	.word	0x6d617320
20026d68:	6c622065 	.word	0x6c622065
20026d6c:	6c203a6b 	.word	0x6c203a6b
20026d70:	6369676f 	.word	0x6369676f
20026d74:	64252030 	.word	0x64252030
20026d78:	6870202c 	.word	0x6870202c
20026d7c:	25203079 	.word	0x25203079
20026d80:	6c202c64 	.word	0x6c202c64
20026d84:	6369676f 	.word	0x6369676f
20026d88:	64252031 	.word	0x64252031
20026d8c:	6870202c 	.word	0x6870202c
20026d90:	25203179 	.word	0x25203179
20026d94:	4d000a64 	.word	0x4d000a64
20026d98:	65207061 	.word	0x65207061
20026d9c:	726f7272 	.word	0x726f7272
20026da0:	6c203a30 	.word	0x6c203a30
20026da4:	6369676f 	.word	0x6369676f
20026da8:	2c642520 	.word	0x2c642520
20026dac:	79687020 	.word	0x79687020
20026db0:	0a642520 	.word	0x0a642520
20026db4:	74654700 	.word	0x74654700
20026db8:	70616d20 	.word	0x70616d20
20026dbc:	6f6c6220 	.word	0x6f6c6220
20026dc0:	65206b63 	.word	0x65206b63
20026dc4:	726f7272 	.word	0x726f7272
20026dc8:	20642520 	.word	0x20642520
20026dcc:	203e2d2d 	.word	0x203e2d2d
20026dd0:	000a6425 	.word	0x000a6425
20026dd4:	204d4242 	.word	0x204d4242
20026dd8:	73726576 	.word	0x73726576
20026ddc:	206e6f69 	.word	0x206e6f69
20026de0:	20746f6e 	.word	0x20746f6e
20026de4:	72636e69 	.word	0x72636e69
20026de8:	65736165 	.word	0x65736165
20026dec:	70203a64 	.word	0x70203a64
20026df0:	20766572 	.word	0x20766572
20026df4:	202c6425 	.word	0x202c6425
20026df8:	72727563 	.word	0x72727563
20026dfc:	0a642520 	.word	0x0a642520
20026e00:	54414400 	.word	0x54414400
20026e04:	6f6e2041 	.word	0x6f6e2041
20026e08:	65722074 	.word	0x65722074
20026e0c:	6e6f7361 	.word	0x6e6f7361
20026e10:	656c6261 	.word	0x656c6261
20026e14:	206e6920 	.word	0x206e6920
20026e18:	204d4242 	.word	0x204d4242
20026e1c:	206b6c62 	.word	0x206b6c62
20026e20:	70206425 	.word	0x70206425
20026e24:	20656761 	.word	0x20656761
20026e28:	203a6425 	.word	0x203a6425
20026e2c:	78257830 	.word	0x78257830
20026e30:	6552000a 	.word	0x6552000a
20026e34:	62206461 	.word	0x62206461
20026e38:	62206d62 	.word	0x62206d62
20026e3c:	25206b6c 	.word	0x25206b6c
20026e40:	61702064 	.word	0x61702064
20026e44:	25206567 	.word	0x25206567
20026e48:	61662064 	.word	0x61662064
20026e4c:	000a6c69 	.word	0x000a6c69
20026e50:	61766e49 	.word	0x61766e49
20026e54:	2064696c 	.word	0x2064696c
20026e58:	204d4242 	.word	0x204d4242
20026e5c:	20584449 	.word	0x20584449
20026e60:	000a6425 	.word	0x000a6425
20026e64:	25203156 	.word	0x25203156
20026e68:	6e692064 	.word	0x6e692064
20026e6c:	6f6c6220 	.word	0x6f6c6220
20026e70:	25206b63 	.word	0x25206b63
20026e74:	56202c64 	.word	0x56202c64
20026e78:	64252032 	.word	0x64252032
20026e7c:	206e6920 	.word	0x206e6920
20026e80:	636f6c62 	.word	0x636f6c62
20026e84:	6425206b 	.word	0x6425206b
20026e88:	6153000a 	.word	0x6153000a
20026e8c:	6874656d 	.word	0x6874656d
20026e90:	20676e69 	.word	0x20676e69
20026e94:	7473756d 	.word	0x7473756d
20026e98:	20656220 	.word	0x20656220
20026e9c:	6e6f7277 	.word	0x6e6f7277
20026ea0:	67202c67 	.word	0x67202c67
20026ea4:	6e207465 	.word	0x6e207465
20026ea8:	76207765 	.word	0x76207765
20026eac:	69737265 	.word	0x69737265
20026eb0:	25206e6f 	.word	0x25206e6f
20026eb4:	6f642064 	.word	0x6f642064
20026eb8:	746f6e20 	.word	0x746f6e20
20026ebc:	6d617320 	.word	0x6d617320
20026ec0:	6f742065 	.word	0x6f742065
20026ec4:	65727020 	.word	0x65727020
20026ec8:	68632076 	.word	0x68632076
20026ecc:	206b6365 	.word	0x206b6365
20026ed0:	000a6425 	.word	0x000a6425
20026ed4:	20435243 	.word	0x20435243
20026ed8:	63656863 	.word	0x63656863
20026edc:	7265206b 	.word	0x7265206b
20026ee0:	20726f72 	.word	0x20726f72
20026ee4:	6552000a 	.word	0x6552000a
20026ee8:	62206461 	.word	0x62206461
20026eec:	62206d62 	.word	0x62206d62
20026ef0:	25206b6c 	.word	0x25206b6c
20026ef4:	61702064 	.word	0x61702064
20026ef8:	25206567 	.word	0x25206567
20026efc:	61642064 	.word	0x61642064
20026f00:	6e206174 	.word	0x6e206174
20026f04:	7720746f 	.word	0x7720746f
20026f08:	65746972 	.word	0x65746972
20026f0c:	726f6620 	.word	0x726f6620
20026f10:	646e3220 	.word	0x646e3220
20026f14:	6d697420 	.word	0x6d697420
20026f18:	52000a65 	.word	0x52000a65
20026f1c:	20646165 	.word	0x20646165
20026f20:	206d6262 	.word	0x206d6262
20026f24:	206b6c62 	.word	0x206b6c62
20026f28:	70206425 	.word	0x70206425
20026f2c:	20656761 	.word	0x20656761
20026f30:	66206425 	.word	0x66206425
20026f34:	206c6961 	.word	0x206c6961
20026f38:	20726f66 	.word	0x20726f66
20026f3c:	20646e32 	.word	0x20646e32
20026f40:	656d6974 	.word	0x656d6974
20026f44:	4c000a3f 	.word	0x4c000a3f
20026f48:	73657461 	.word	0x73657461
20026f4c:	65762074 	.word	0x65762074
20026f50:	6f697372 	.word	0x6f697372
20026f54:	6425206e 	.word	0x6425206e
20026f58:	6547000a 	.word	0x6547000a
20026f5c:	68702074 	.word	0x68702074
20026f60:	6c622079 	.word	0x6c622079
20026f64:	6f66206b 	.word	0x6f66206b
20026f68:	64252072 	.word	0x64252072
20026f6c:	69616620 	.word	0x69616620
20026f70:	6877206c 	.word	0x6877206c
20026f74:	72206e65 	.word	0x72206e65
20026f78:	0a646165 	.word	0x0a646165
20026f7c:	6f6c4200 	.word	0x6f6c4200
20026f80:	25206b63 	.word	0x25206b63
20026f84:	72652064 	.word	0x72652064
20026f88:	20657361 	.word	0x20657361
20026f8c:	6c696166 	.word	0x6c696166
20026f90:	616d202c 	.word	0x616d202c
20026f94:	61206b72 	.word	0x61206b72
20026f98:	61622073 	.word	0x61622073
20026f9c:	42000a64 	.word	0x42000a64
20026fa0:	6b636f6c 	.word	0x6b636f6c
20026fa4:	20642520 	.word	0x20642520
20026fa8:	63656863 	.word	0x63656863
20026fac:	7361206b 	.word	0x7361206b
20026fb0:	64616220 	.word	0x64616220
20026fb4:	6f6c6220 	.word	0x6f6c6220
20026fb8:	000a6b63 	.word	0x000a6b63
20026fbc:	636f6c42 	.word	0x636f6c42
20026fc0:	6425206b 	.word	0x6425206b
20026fc4:	20736920 	.word	0x20736920
20026fc8:	20646162 	.word	0x20646162
20026fcc:	75206e69 	.word	0x75206e69
20026fd0:	20726573 	.word	0x20726573
20026fd4:	636f6c62 	.word	0x636f6c62
20026fd8:	62000a6b 	.word	0x62000a6b
20026fdc:	25206461 	.word	0x25206461
20026fe0:	72202c64 	.word	0x72202c64
20026fe4:	616c7065 	.word	0x616c7065
20026fe8:	25206563 	.word	0x25206563
20026fec:	4e000a64 	.word	0x4e000a64
20026ff0:	6162206f 	.word	0x6162206f
20026ff4:	70756b63 	.word	0x70756b63
20026ff8:	6f6c6220 	.word	0x6f6c6220
20026ffc:	61206b63 	.word	0x61206b63
20027000:	6d20796e 	.word	0x6d20796e
20027004:	0a65726f 	.word	0x0a65726f
20027008:	706d6500 	.word	0x706d6500
2002700c:	74207974 	.word	0x74207974
20027010:	656c6261 	.word	0x656c6261
20027014:	20642520 	.word	0x20642520
20027018:	20746f6e 	.word	0x20746f6e
2002701c:	756f6e65 	.word	0x756f6e65
20027020:	66206867 	.word	0x66206867
20027024:	6920726f 	.word	0x6920726f
20027028:	6974696e 	.word	0x6974696e
2002702c:	000a6c61 	.word	0x000a6c61
20027030:	61647055 	.word	0x61647055
20027034:	74206574 	.word	0x74206574
20027038:	656c6261 	.word	0x656c6261
2002703c:	206f7420 	.word	0x206f7420
20027040:	73616c66 	.word	0x73616c66
20027044:	6f642068 	.word	0x6f642068
20027048:	000a656e 	.word	0x000a656e
2002704c:	74696e49 	.word	0x74696e49
20027050:	206c6169 	.word	0x206c6169
20027054:	6c626174 	.word	0x6c626174
20027058:	61662065 	.word	0x61662065
2002705c:	000a6c69 	.word	0x000a6c69
20027060:	204d4242 	.word	0x204d4242
20027064:	74696e69 	.word	0x74696e69
20027068:	696c6169 	.word	0x696c6169
2002706c:	2064657a 	.word	0x2064657a
20027070:	6f666562 	.word	0x6f666562
20027074:	202c6572 	.word	0x202c6572
20027078:	6e206f64 	.word	0x6e206f64
2002707c:	6920746f 	.word	0x6920746f
20027080:	2074696e 	.word	0x2074696e
20027084:	20796e61 	.word	0x20796e61
20027088:	65726f6d 	.word	0x65726f6d
2002708c:	4544000a 	.word	0x4544000a
20027090:	64252054 	.word	0x64252054
20027094:	64616220 	.word	0x64616220
20027098:	4c42000a 	.word	0x4c42000a
2002709c:	6425204b 	.word	0x6425204b
200270a0:	61657220 	.word	0x61657220
200270a4:	61662064 	.word	0x61662064
200270a8:	202c6c69 	.word	0x202c6c69
200270ac:	6b72616d 	.word	0x6b72616d
200270b0:	20736120 	.word	0x20736120
200270b4:	0a646162 	.word	0x0a646162
200270b8:	74656400 	.word	0x74656400
200270bc:	6d626220 	.word	0x6d626220
200270c0:	62617420 	.word	0x62617420
200270c4:	7720656c 	.word	0x7720656c
200270c8:	20687469 	.word	0x20687469
200270cc:	202c6425 	.word	0x202c6425
200270d0:	202c6425 	.word	0x202c6425
200270d4:	000a6425 	.word	0x000a6425
200270d8:	65746564 	.word	0x65746564
200270dc:	72207463 	.word	0x72207463
200270e0:	6c757365 	.word	0x6c757365
200270e4:	64252074 	.word	0x64252074
200270e8:	3176000a 	.word	0x3176000a
200270ec:	20642520 	.word	0x20642520
200270f0:	62206e69 	.word	0x62206e69
200270f4:	25206b6c 	.word	0x25206b6c
200270f8:	76202c64 	.word	0x76202c64
200270fc:	64252032 	.word	0x64252032
20027100:	206e6920 	.word	0x206e6920
20027104:	636f6c62 	.word	0x636f6c62
20027108:	6425206b 	.word	0x6425206b
2002710c:	6843000a 	.word	0x6843000a
20027110:	206b6365 	.word	0x206b6365
20027114:	206d6262 	.word	0x206d6262
20027118:	6c626174 	.word	0x6c626174
2002711c:	61662065 	.word	0x61662065
20027120:	000a6c69 	.word	0x000a6c69
20027124:	65746564 	.word	0x65746564
20027128:	72207463 	.word	0x72207463
2002712c:	6c757365 	.word	0x6c757365
20027130:	64252074 	.word	0x64252074
20027134:	746f6e20 	.word	0x746f6e20
20027138:	61657220 	.word	0x61657220
2002713c:	616e6f73 	.word	0x616e6f73
20027140:	0a656c62 	.word	0x0a656c62
20027144:	4d424200 	.word	0x4d424200
20027148:	4d454d20 	.word	0x4d454d20
2002714c:	7463203a 	.word	0x7463203a
20027150:	70252078 	.word	0x70252078
20027154:	616d202c 	.word	0x616d202c
20027158:	25203170 	.word	0x25203170
2002715c:	6d202c70 	.word	0x6d202c70
20027160:	20327061 	.word	0x20327061
20027164:	0a207025 	.word	0x0a207025
20027168:	66697300 	.word	0x66697300
2002716c:	6d62625f 	.word	0x6d62625f
20027170:	696e695f 	.word	0x696e695f
20027174:	6f642074 	.word	0x6f642074
20027178:	000a656e 	.word	0x000a656e
2002717c:	2b302d23 	.word	0x2b302d23
20027180:	6c680020 	.word	0x6c680020
20027184:	6665004c 	.word	0x6665004c
20027188:	47464567 	.word	0x47464567
2002718c:	32313000 	.word	0x32313000
20027190:	36353433 	.word	0x36353433
20027194:	41393837 	.word	0x41393837
20027198:	45444342 	.word	0x45444342
2002719c:	31300046 	.word	0x31300046
200271a0:	35343332 	.word	0x35343332
200271a4:	39383736 	.word	0x39383736
200271a8:	64636261 	.word	0x64636261
200271ac:	00006665 	.word	0x00006665
200271b0:	50042000 	.word	0x50042000
200271b4:	00000002 	.word	0x00000002
200271b8:	12000000 	.word	0x12000000
200271bc:	00000004 	.word	0x00000004
200271c0:	00000000 	.word	0x00000000
200271c4:	50041000 	.word	0x50041000
200271c8:	00000002 	.word	0x00000002
200271cc:	10000000 	.word	0x10000000
200271d0:	00000004 	.word	0x00000004
200271d4:	00000000 	.word	0x00000000
200271d8:	50043000 	.word	0x50043000
200271dc:	00000002 	.word	0x00000002
200271e0:	14000000 	.word	0x14000000
200271e4:	00000004 	.word	0x00000004
200271e8:	00000000 	.word	0x00000000

200271ec <bf0_psram_cfg>:
200271ec:	20026d1f 50041000 00040005 10000000     .m. ...P........
200271fc:	20027cd9 20026d26 50042000 00040005     .|. &m. . .P....
2002720c:	12000000 20027f45                       ....E.. 

20027214 <pad_fsel_func_tbls>:
20027214:	2002780c 20027800 200277f4 200277e8     .x. .x. .w. .w. 
20027224:	200277dc 200277d0 200277c4 200277b8     .w. .w. .w. .w. 
20027234:	200277ac 2002779c 20027790 20027780     .w. .w. .w. .w. 
20027244:	2002776c 20027764 20027758 2002774c     lw. dw. Xw. Lw. 
20027254:	20027740 20027734 20027728 20027718     @w. 4w. (w. .w. 
20027264:	20027708 200276f8 200276e8 200276d8     .w. .v. .v. .v. 
20027274:	200276c8 200276b4 200276a4 20027698     .v. .v. .v. .v. 
20027284:	20027684 20027670 2002765c 20027648     .v. pv. \v. Hv. 
20027294:	20027634 20027620 2002760c 200275fc     4v.  v. .v. .u. 
200272a4:	200275f0 200275dc 200275cc 200275bc     .u. .u. .u. .u. 
200272b4:	200275ac 2002759c 2002758c 2002757c     .u. .u. .u. |u. 
200272c4:	2002756c 2002755c 2002754c 20027544     lu. \u. Lu. Du. 
200272d4:	20027534 20027524 20027510 200274fc     4u. $u. .u. .t. 
200272e4:	200274ec 200274dc 200274cc 200274bc     .t. .t. .t. .t. 
200272f4:	200274b0 200274a0 20027494 20027488     .t. .t. .t. .t. 
20027304:	20027480 20027478 20027470 2002745c     .t. xt. pt. \t. 
20027314:	2002744c 20027438 20027424 20027414     Lt. 8t. $t. .t. 
20027324:	20027404 200273f4 200273e4 200273d8     .t. .s. .s. .s. 
20027334:	200273cc 200273c0 200273b4 200273a8     .s. .s. .s. .s. 
20027344:	2002739c 20027394 2002738c 20027384     .s. .s. .s. .s. 
20027354:	2002737c 20027374 2002736c 20027364     |s. ts. ls. ds. 

20027364 <pad_pa57_fsel_func_tbl>:
20027364:	01670000 00000000                       ..g.....

2002736c <pad_pa56_fsel_func_tbl>:
2002736c:	01660000 00000000                       ..f.....

20027374 <pad_pa55_fsel_func_tbl>:
20027374:	01650000 00000000                       ..e.....

2002737c <pad_pa54_fsel_func_tbl>:
2002737c:	01640000 00000000                       ..d.....

20027384 <pad_pa53_fsel_func_tbl>:
20027384:	01630000 00000000                       ..c.....

2002738c <pad_pa52_fsel_func_tbl>:
2002738c:	01620000 00000000                       ..b.....

20027394 <pad_pa51_fsel_func_tbl>:
20027394:	01610000 00000000                       ..a.....

2002739c <pad_pa50_fsel_func_tbl>:
2002739c:	01600000 01870003 00000000              ..`.........

200273a8 <pad_pa49_fsel_func_tbl>:
200273a8:	015f0000 01860003 00000000              .._.........

200273b4 <pad_pa48_fsel_func_tbl>:
200273b4:	015e0000 01850003 00000000              ..^.........

200273c0 <pad_pa47_fsel_func_tbl>:
200273c0:	015d0000 01830003 00000000              ..].........

200273cc <pad_pa46_fsel_func_tbl>:
200273cc:	015c0000 01890003 00000000              ..\.........

200273d8 <pad_pa45_fsel_func_tbl>:
200273d8:	015b0000 01880003 00000000              ..[.........

200273e4 <pad_pa44_fsel_func_tbl>:
200273e4:	015a0000 018c0001 01b70007 00000000     ..Z.............

200273f4 <pad_pa43_fsel_func_tbl>:
200273f4:	01590000 018b0001 01b60007 00000000     ..Y.............

20027404 <pad_pa42_fsel_func_tbl>:
20027404:	01580000 017c0002 01b50007 00000000     ..X...|.........

20027414 <pad_pa41_fsel_func_tbl>:
20027414:	01570000 017b0002 01b40007 00000000     ..W...{.........

20027424 <pad_pa40_fsel_func_tbl>:
20027424:	01560000 01750001 017a0002 01b30007     ..V...u...z.....
20027434:	00000000                                ....

20027438 <pad_pa39_fsel_func_tbl>:
20027438:	01550000 01740001 01780002 01b20007     ..U...t...x.....
20027448:	00000000                                ....

2002744c <pad_pa38_fsel_func_tbl>:
2002744c:	01540000 01760001 017e0002 00000000     ..T...v...~.....

2002745c <pad_pa37_fsel_func_tbl>:
2002745c:	01530000 01770001 017d0002 01b10007     ..S...w...}.....
2002746c:	00000000                                ....

20027470 <pad_pa36_fsel_func_tbl>:
20027470:	01520000 00000000                       ..R.....

20027478 <pad_pa35_fsel_func_tbl>:
20027478:	01510000 00000000                       ..Q.....

20027480 <pad_pa34_fsel_func_tbl>:
20027480:	01500000 00000000                       ..P.....

20027488 <pad_pa33_fsel_func_tbl>:
20027488:	014f0000 01870003 00000000              ..O.........

20027494 <pad_pa32_fsel_func_tbl>:
20027494:	014e0000 01860003 00000000              ..N.........

200274a0 <pad_pa31_fsel_func_tbl>:
200274a0:	014d0000 01850003 01b00007 00000000     ..M.............

200274b0 <pad_pa30_fsel_func_tbl>:
200274b0:	014c0000 01830003 00000000              ..L.........

200274bc <pad_pa29_fsel_func_tbl>:
200274bc:	014b0000 01710001 01890003 00000000     ..K...q.........

200274cc <pad_pa28_fsel_func_tbl>:
200274cc:	014a0000 01700001 01880003 00000000     ..J...p.........

200274dc <pad_pa27_fsel_func_tbl>:
200274dc:	01490000 017c0002 01870003 00000000     ..I...|.........

200274ec <pad_pa26_fsel_func_tbl>:
200274ec:	01480000 017b0002 01860003 00000000     ..H...{.........

200274fc <pad_pa25_fsel_func_tbl>:
200274fc:	01470000 01720001 017a0002 01850003     ..G...r...z.....
2002750c:	00000000                                ....

20027510 <pad_pa24_fsel_func_tbl>:
20027510:	01460000 01730001 01780002 01830003     ..F...s...x.....
20027520:	00000000                                ....

20027524 <pad_pa23_fsel_func_tbl>:
20027524:	01450000 017e0002 01890003 00000000     ..E...~.........

20027534 <pad_pa22_fsel_func_tbl>:
20027534:	01440000 017d0002 01880003 00000000     ..D...}.........

20027544 <pad_pa21_fsel_func_tbl>:
20027544:	01430000 00000000                       ..C.....

2002754c <pad_pa20_fsel_func_tbl>:
2002754c:	01420000 018d0001 01b80007 00000000     ..B.............

2002755c <pad_pa19_fsel_func_tbl>:
2002755c:	01410000 00200001 018c0002 00000000     ..A... .........

2002756c <pad_pa18_fsel_func_tbl>:
2002756c:	01400000 00210001 018b0002 00000000     ..@...!.........

2002757c <pad_pa17_fsel_func_tbl>:
2002757c:	013f0000 012d0001 017c0002 00000000     ..?...-...|.....

2002758c <pad_pa16_fsel_func_tbl>:
2002758c:	013e0000 01260001 017b0002 00000000     ..>...&...{.....

2002759c <pad_pa15_fsel_func_tbl>:
2002759c:	013d0000 012a0001 017a0002 00000000     ..=...*...z.....

200275ac <pad_pa14_fsel_func_tbl>:
200275ac:	013c0000 012c0001 01780002 00000000     ..<...,...x.....

200275bc <pad_pa13_fsel_func_tbl>:
200275bc:	013b0000 012b0001 017e0002 00000000     ..;...+...~.....

200275cc <pad_pa12_fsel_func_tbl>:
200275cc:	013a0000 01270001 017d0002 00000000     ..:...'...}.....

200275dc <pad_pa11_fsel_func_tbl>:
200275dc:	01390000 01280001 017c0002 018a0007     ..9...(...|.....
200275ec:	00000000                                ....

200275f0 <pad_pa10_fsel_func_tbl>:
200275f0:	01380000 017b0002 00000000              ..8...{.....

200275fc <pad_pa09_fsel_func_tbl>:
200275fc:	01370000 017a0002 01af0007 00000000     ..7...z.........

2002760c <pad_pa08_fsel_func_tbl>:
2002760c:	01360000 016d0001 01780002 01ae0007     ..6...m...x.....
2002761c:	00000000                                ....

20027620 <pad_pa07_fsel_func_tbl>:
20027620:	01350000 016c0001 017e0002 01ad0007     ..5...l...~.....
20027630:	00000000                                ....

20027634 <pad_pa06_fsel_func_tbl>:
20027634:	01340000 016b0001 017d0002 01ac0007     ..4...k...}.....
20027644:	00000000                                ....

20027648 <pad_pa05_fsel_func_tbl>:
20027648:	01330000 016a0001 01870003 01ab0007     ..3...j.........
20027658:	00000000                                ....

2002765c <pad_pa04_fsel_func_tbl>:
2002765c:	01320000 01690001 01860003 01aa0007     ..2...i.........
2002766c:	00000000                                ....

20027670 <pad_pa03_fsel_func_tbl>:
20027670:	01310000 01680001 01850003 01a90007     ..1...h.........
20027680:	00000000                                ....

20027684 <pad_pa02_fsel_func_tbl>:
20027684:	01300000 016f0001 01830003 01a80007     ..0...o.........
20027694:	00000000                                ....

20027698 <pad_pa01_fsel_func_tbl>:
20027698:	012f0000 01890003 00000000              ../.........

200276a4 <pad_pa00_fsel_func_tbl>:
200276a4:	012e0000 016e0001 01880003 00000000     ......n.........

200276b4 <pad_sb12_fsel_func_tbl>:
200276b4:	011a0001 011b0002 01180003 01160004     ................
200276c4:	00000000                                ....

200276c8 <pad_sb11_fsel_func_tbl>:
200276c8:	01250001 01160003 01210004 00000000     ..%.......!.....

200276d8 <pad_sb10_fsel_func_tbl>:
200276d8:	01240001 011b0003 011e0004 00000000     ..$.............

200276e8 <pad_sb09_fsel_func_tbl>:
200276e8:	01230001 01250003 01260004 00000000     ..#...%...&.....

200276f8 <pad_sb08_fsel_func_tbl>:
200276f8:	01220001 01240003 012d0004 00000000     .."...$...-.....

20027708 <pad_sb07_fsel_func_tbl>:
20027708:	01160001 01230003 012a0004 00000000     ......#...*.....

20027718 <pad_sb06_fsel_func_tbl>:
20027718:	01170001 01220003 01180004 00000000     ......".........

20027728 <pad_sb05_fsel_func_tbl>:
20027728:	01180001 011f0004 00000000              ............

20027734 <pad_sb04_fsel_func_tbl>:
20027734:	01210001 01200004 00000000              ..!... .....

20027740 <pad_sb03_fsel_func_tbl>:
20027740:	01200001 01270004 00000000              .. ...'.....

2002774c <pad_sb02_fsel_func_tbl>:
2002774c:	011f0001 012b0004 00000000              ......+.....

20027758 <pad_sb01_fsel_func_tbl>:
20027758:	011e0001 012c0004 00000000              ......,.....

20027764 <pad_sb00_fsel_func_tbl>:
20027764:	01190001 00000000                       ........

2002776c <pad_sa12_fsel_func_tbl>:
2002776c:	010a0001 010b0002 01080003 01020004     ................
2002777c:	00000000                                ....

20027780 <pad_sa11_fsel_func_tbl>:
20027780:	01150001 01060003 01050004 00000000     ................

20027790 <pad_sa10_fsel_func_tbl>:
20027790:	01140001 01000004 00000000              ............

2002779c <pad_sa09_fsel_func_tbl>:
2002779c:	01130001 010b0003 01050004 00000000     ................

200277ac <pad_sa08_fsel_func_tbl>:
200277ac:	01120001 01150003 00000000              ............

200277b8 <pad_sa07_fsel_func_tbl>:
200277b8:	01060001 01140003 00000000              ............

200277c4 <pad_sa06_fsel_func_tbl>:
200277c4:	01070001 01130003 00000000              ............

200277d0 <pad_sa05_fsel_func_tbl>:
200277d0:	01080001 01120003 00000000              ............

200277dc <pad_sa04_fsel_func_tbl>:
200277dc:	01110001 01040004 00000000              ............

200277e8 <pad_sa03_fsel_func_tbl>:
200277e8:	01100001 01010004 00000000              ............

200277f4 <pad_sa02_fsel_func_tbl>:
200277f4:	010f0001 01030004 00000000              ............

20027800 <pad_sa01_fsel_func_tbl>:
20027800:	010e0001 01040004 00000000              ............

2002780c <pad_sa00_fsel_func_tbl>:
2002780c:	01090001 01010004 00000000 00000000     ................
2002781c:	04030201 00000000 01060204              ............

20027828 <hpsys_dll2_limit>:
	...
20027830:	112a8800 112a8800                       ..*...*.

20027838 <hpsys_dvfs_config>:
20027838:	000906fb 00100330 000a08fd 00110331     ....0.......1...
20027848:	000d0b00 00130213 000f0e02 00130213     ................

20027858 <crc32tab>:
20027858:	00000000 77073096 ee0e612c 990951ba     .....0.w,a...Q..
20027868:	076dc419 706af48f e963a535 9e6495a3     ..m...jp5.c...d.
20027878:	0edb8832 79dcb8a4 e0d5e91e 97d2d988     2......y........
20027888:	09b64c2b 7eb17cbd e7b82d07 90bf1d91     +L...|.~.-......
20027898:	1db71064 6ab020f2 f3b97148 84be41de     d.... .jHq...A..
200278a8:	1adad47d 6ddde4eb f4d4b551 83d385c7     }......mQ.......
200278b8:	136c9856 646ba8c0 fd62f97a 8a65c9ec     V.l...kdz.b...e.
200278c8:	14015c4f 63066cd9 fa0f3d63 8d080df5     O\...l.cc=......
200278d8:	3b6e20c8 4c69105e d56041e4 a2677172     . n;^.iL.A`.rqg.
200278e8:	3c03e4d1 4b04d447 d20d85fd a50ab56b     ...<G..K....k...
200278f8:	35b5a8fa 42b2986c dbbbc9d6 acbcf940     ...5l..B....@...
20027908:	32d86ce3 45df5c75 dcd60dcf abd13d59     .l.2u\.E....Y=..
20027918:	26d930ac 51de003a c8d75180 bfd06116     .0.&:..Q.Q...a..
20027928:	21b4f4b5 56b3c423 cfba9599 b8bda50f     ...!#..V........
20027938:	2802b89e 5f058808 c60cd9b2 b10be924     ...(..._....$...
20027948:	2f6f7c87 58684c11 c1611dab b6662d3d     .|o/.LhX..a.=-f.
20027958:	76dc4190 01db7106 98d220bc efd5102a     .A.v.q... ..*...
20027968:	71b18589 06b6b51f 9fbfe4a5 e8b8d433     ...q........3...
20027978:	7807c9a2 0f00f934 9609a88e e10e9818     ...x4...........
20027988:	7f6a0dbb 086d3d2d 91646c97 e6635c01     ..j.-=m..ld..\c.
20027998:	6b6b51f4 1c6c6162 856530d8 f262004e     .Qkkbal..0e.N.b.
200279a8:	6c0695ed 1b01a57b 8208f4c1 f50fc457     ...l{.......W...
200279b8:	65b0d9c6 12b7e950 8bbeb8ea fcb9887c     ...eP.......|...
200279c8:	62dd1ddf 15da2d49 8cd37cf3 fbd44c65     ...bI-...|..eL..
200279d8:	4db26158 3ab551ce a3bc0074 d4bb30e2     Xa.M.Q.:t....0..
200279e8:	4adfa541 3dd895d7 a4d1c46d d3d6f4fb     A..J...=m.......
200279f8:	4369e96a 346ed9fc ad678846 da60b8d0     j.iC..n4F.g...`.
20027a08:	44042d73 33031de5 aa0a4c5f dd0d7cc9     s-.D...3_L...|..
20027a18:	5005713c 270241aa be0b1010 c90c2086     <q.P.A.'..... ..
20027a28:	5768b525 206f85b3 b966d409 ce61e49f     %.hW..o ..f...a.
20027a38:	5edef90e 29d9c998 b0d09822 c7d7a8b4     ...^...)".......
20027a48:	59b33d17 2eb40d81 b7bd5c3b c0ba6cad     .=.Y....;\...l..
20027a58:	edb88320 9abfb3b6 03b6e20c 74b1d29a      ..............t
20027a68:	ead54739 9dd277af 04db2615 73dc1683     9G...w...&.....s
20027a78:	e3630b12 94643b84 0d6d6a3e 7a6a5aa8     ..c..;d.>jm..Zjz
20027a88:	e40ecf0b 9309ff9d 0a00ae27 7d079eb1     ........'......}
20027a98:	f00f9344 8708a3d2 1e01f268 6906c2fe     D.......h......i
20027aa8:	f762575d 806567cb 196c3671 6e6b06e7     ]Wb..ge.q6l...kn
20027ab8:	fed41b76 89d32be0 10da7a5a 67dd4acc     v....+..Zz...J.g
20027ac8:	f9b9df6f 8ebeeff9 17b7be43 60b08ed5     o.......C......`
20027ad8:	d6d6a3e8 a1d1937e 38d8c2c4 4fdff252     ....~......8R..O
20027ae8:	d1bb67f1 a6bc5767 3fb506dd 48b2364b     .g..gW.....?K6.H
20027af8:	d80d2bda af0a1b4c 36034af6 41047a60     .+..L....J.6`z.A
20027b08:	df60efc3 a867df55 316e8eef 4669be79     ..`.U.g...n1y.iF
20027b18:	cb61b38c bc66831a 256fd2a0 5268e236     ..a...f...o%6.hR
20027b28:	cc0c7795 bb0b4703 220216b9 5505262f     .w...G....."/&.U
20027b38:	c5ba3bbe b2bd0b28 2bb45a92 5cb36a04     .;..(....Z.+.j.\
20027b48:	c2d7ffa7 b5d0cf31 2cd99e8b 5bdeae1d     ....1......,...[
20027b58:	9b64c2b0 ec63f226 756aa39c 026d930a     ..d.&.c...ju..m.
20027b68:	9c0906a9 eb0e363f 72076785 05005713     ....?6...g.r.W..
20027b78:	95bf4a82 e2b87a14 7bb12bae 0cb61b38     .J...z...+.{8...
20027b88:	92d28e9b e5d5be0d 7cdcefb7 0bdbdf21     ...........|!...
20027b98:	86d3d2d4 f1d4e242 68ddb3f8 1fda836e     ....B......hn...
20027ba8:	81be16cd f6b9265b 6fb077e1 18b74777     ....[&...w.owG..
20027bb8:	88085ae6 ff0f6a70 66063bca 11010b5c     .Z..pj...;.f\...
20027bc8:	8f659eff f862ae69 616bffd3 166ccf45     ..e.i.b...kaE.l.
20027bd8:	a00ae278 d70dd2ee 4e048354 3903b3c2     x.......T..N...9
20027be8:	a7672661 d06016f7 4969474d 3e6e77db     a&g...`.MGiI.wn>
20027bf8:	aed16a4a d9d65adc 40df0b66 37d83bf0     Jj...Z..f..@.;.7
20027c08:	a9bcae53 debb9ec5 47b2cf7f 30b5ffe9     S..........G...0
20027c18:	bdbdf21c cabac28a 53b39330 24b4a3a6     ........0..S...$
20027c28:	bad03605 cdd70693 54de5729 23d967bf     .6......)W.T.g.#
20027c38:	b3667a2e c4614ab8 5d681b02 2a6f2b94     .zf..Ja...h].+o*
20027c48:	b40bbe37 c30c8ea1 5a05df1b 2d02ef8d     7..........Z...-

20027c58 <_init>:
20027c58:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20027c5a:	bf00      	nop
20027c5c:	bcf8      	pop	{r3, r4, r5, r6, r7}
20027c5e:	bc08      	pop	{r3}
20027c60:	469e      	mov	lr, r3
20027c62:	4770      	bx	lr

20027c64 <_fini>:
20027c64:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
20027c66:	bf00      	nop
20027c68:	bcf8      	pop	{r3, r4, r5, r6, r7}
20027c6a:	bc08      	pop	{r3}
20027c6c:	469e      	mov	lr, r3
20027c6e:	4770      	bx	lr

20027c70 <__EH_FRAME_BEGIN__>:
20027c70:	0000 0000                                   ....

Disassembly of section .l1_ret_text_bsp_psram_init_info:

20027c74 <bsp_psram_init_info>:
20027c74:	4b06      	ldr	r3, [pc, #24]	@ (20027c90 <bsp_psram_init_info+0x1c>)
20027c76:	2000      	movs	r0, #0
20027c78:	685a      	ldr	r2, [r3, #4]
20027c7a:	4b06      	ldr	r3, [pc, #24]	@ (20027c94 <bsp_psram_init_info+0x20>)
20027c7c:	f3c2 3101 	ubfx	r1, r2, #12, #2
20027c80:	7059      	strb	r1, [r3, #1]
20027c82:	2101      	movs	r1, #1
20027c84:	f3c2 3281 	ubfx	r2, r2, #14, #2
20027c88:	7019      	strb	r1, [r3, #0]
20027c8a:	70da      	strb	r2, [r3, #3]
20027c8c:	7099      	strb	r1, [r3, #2]
20027c8e:	4770      	bx	lr
20027c90:	5000b000 	.word	0x5000b000
20027c94:	2004c990 	.word	0x2004c990

Disassembly of section .l1_ret_text_bsp_psram_get_mpi_mode:

20027c98 <bsp_psram_get_mpi_mode>:
20027c98:	2801      	cmp	r0, #1
20027c9a:	b510      	push	{r4, lr}
20027c9c:	d10a      	bne.n	20027cb4 <bsp_psram_get_mpi_mode+0x1c>
20027c9e:	4c0b      	ldr	r4, [pc, #44]	@ (20027ccc <bsp_psram_get_mpi_mode+0x34>)
20027ca0:	7823      	ldrb	r3, [r4, #0]
20027ca2:	b90b      	cbnz	r3, 20027ca8 <bsp_psram_get_mpi_mode+0x10>
20027ca4:	f7ff ffe6 	bl	20027c74 <bsp_psram_init_info>
20027ca8:	7863      	ldrb	r3, [r4, #1]
20027caa:	4a09      	ldr	r2, [pc, #36]	@ (20027cd0 <bsp_psram_get_mpi_mode+0x38>)
20027cac:	5cd0      	ldrb	r0, [r2, r3]
20027cae:	f000 000f 	and.w	r0, r0, #15
20027cb2:	bd10      	pop	{r4, pc}
20027cb4:	2802      	cmp	r0, #2
20027cb6:	d107      	bne.n	20027cc8 <bsp_psram_get_mpi_mode+0x30>
20027cb8:	4c04      	ldr	r4, [pc, #16]	@ (20027ccc <bsp_psram_get_mpi_mode+0x34>)
20027cba:	78a3      	ldrb	r3, [r4, #2]
20027cbc:	b90b      	cbnz	r3, 20027cc2 <bsp_psram_get_mpi_mode+0x2a>
20027cbe:	f7ff ffd9 	bl	20027c74 <bsp_psram_init_info>
20027cc2:	78e3      	ldrb	r3, [r4, #3]
20027cc4:	4a03      	ldr	r2, [pc, #12]	@ (20027cd4 <bsp_psram_get_mpi_mode+0x3c>)
20027cc6:	e7f1      	b.n	20027cac <bsp_psram_get_mpi_mode+0x14>
20027cc8:	2000      	movs	r0, #0
20027cca:	e7f2      	b.n	20027cb2 <bsp_psram_get_mpi_mode+0x1a>
20027ccc:	2004c990 	.word	0x2004c990
20027cd0:	20028354 	.word	0x20028354
20027cd4:	20028350 	.word	0x20028350

Disassembly of section .l1_ret_text_bsp_psram1_pinmux_init:

20027cd8 <bsp_psram1_pinmux_init>:
20027cd8:	b538      	push	{r3, r4, r5, lr}
20027cda:	4c98      	ldr	r4, [pc, #608]	@ (20027f3c <bsp_psram1_pinmux_init+0x264>)
20027cdc:	7823      	ldrb	r3, [r4, #0]
20027cde:	b90b      	cbnz	r3, 20027ce4 <bsp_psram1_pinmux_init+0xc>
20027ce0:	f7ff ffc8 	bl	20027c74 <bsp_psram_init_info>
20027ce4:	7863      	ldrb	r3, [r4, #1]
20027ce6:	4a96      	ldr	r2, [pc, #600]	@ (20027f40 <bsp_psram1_pinmux_init+0x268>)
20027ce8:	5cd4      	ldrb	r4, [r2, r3]
20027cea:	0924      	lsrs	r4, r4, #4
20027cec:	2c01      	cmp	r4, #1
20027cee:	d175      	bne.n	20027ddc <bsp_psram1_pinmux_init+0x104>
20027cf0:	4623      	mov	r3, r4
20027cf2:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027cf6:	f44f 7187 	mov.w	r1, #270	@ 0x10e
20027cfa:	2002      	movs	r0, #2
20027cfc:	f7fc fc26 	bl	2002454c <HAL_PIN_Set>
20027d00:	4623      	mov	r3, r4
20027d02:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d06:	f240 110f 	movw	r1, #271	@ 0x10f
20027d0a:	2003      	movs	r0, #3
20027d0c:	f7fc fc1e 	bl	2002454c <HAL_PIN_Set>
20027d10:	4623      	mov	r3, r4
20027d12:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d16:	f44f 7188 	mov.w	r1, #272	@ 0x110
20027d1a:	2004      	movs	r0, #4
20027d1c:	f7fc fc16 	bl	2002454c <HAL_PIN_Set>
20027d20:	4623      	mov	r3, r4
20027d22:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d26:	f240 1111 	movw	r1, #273	@ 0x111
20027d2a:	2005      	movs	r0, #5
20027d2c:	f7fc fc0e 	bl	2002454c <HAL_PIN_Set>
20027d30:	4623      	mov	r3, r4
20027d32:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d36:	f44f 7189 	mov.w	r1, #274	@ 0x112
20027d3a:	2009      	movs	r0, #9
20027d3c:	f7fc fc06 	bl	2002454c <HAL_PIN_Set>
20027d40:	4623      	mov	r3, r4
20027d42:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d46:	f240 1113 	movw	r1, #275	@ 0x113
20027d4a:	200a      	movs	r0, #10
20027d4c:	f7fc fbfe 	bl	2002454c <HAL_PIN_Set>
20027d50:	4623      	mov	r3, r4
20027d52:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d56:	f44f 718a 	mov.w	r1, #276	@ 0x114
20027d5a:	200b      	movs	r0, #11
20027d5c:	f7fc fbf6 	bl	2002454c <HAL_PIN_Set>
20027d60:	4623      	mov	r3, r4
20027d62:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d66:	f240 1115 	movw	r1, #277	@ 0x115
20027d6a:	200c      	movs	r0, #12
20027d6c:	f7fc fbee 	bl	2002454c <HAL_PIN_Set>
20027d70:	4623      	mov	r3, r4
20027d72:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027d76:	f240 1109 	movw	r1, #265	@ 0x109
20027d7a:	4620      	mov	r0, r4
20027d7c:	f7fc fbe6 	bl	2002454c <HAL_PIN_Set>
20027d80:	4623      	mov	r3, r4
20027d82:	2200      	movs	r2, #0
20027d84:	f44f 7184 	mov.w	r1, #264	@ 0x108
20027d88:	2006      	movs	r0, #6
20027d8a:	f7fc fbdf 	bl	2002454c <HAL_PIN_Set>
20027d8e:	4623      	mov	r3, r4
20027d90:	2200      	movs	r2, #0
20027d92:	f240 1107 	movw	r1, #263	@ 0x107
20027d96:	2007      	movs	r0, #7
20027d98:	f7fc fbd8 	bl	2002454c <HAL_PIN_Set>
20027d9c:	4623      	mov	r3, r4
20027d9e:	2200      	movs	r2, #0
20027da0:	f44f 7183 	mov.w	r1, #262	@ 0x106
20027da4:	2008      	movs	r0, #8
20027da6:	f7fc fbd1 	bl	2002454c <HAL_PIN_Set>
20027daa:	4623      	mov	r3, r4
20027dac:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027db0:	f44f 7185 	mov.w	r1, #266	@ 0x10a
20027db4:	200d      	movs	r0, #13
20027db6:	f7fc fbc9 	bl	2002454c <HAL_PIN_Set>
20027dba:	2500      	movs	r5, #0
20027dbc:	2400      	movs	r4, #0
20027dbe:	2201      	movs	r2, #1
20027dc0:	3401      	adds	r4, #1
20027dc2:	4611      	mov	r1, r2
20027dc4:	4620      	mov	r0, r4
20027dc6:	f7fc fbf1 	bl	200245ac <HAL_PIN_Set_DS0>
20027dca:	2200      	movs	r2, #0
20027dcc:	2101      	movs	r1, #1
20027dce:	4620      	mov	r0, r4
20027dd0:	f7fc fc02 	bl	200245d8 <HAL_PIN_Set_DS1>
20027dd4:	2c0d      	cmp	r4, #13
20027dd6:	d1f2      	bne.n	20027dbe <bsp_psram1_pinmux_init+0xe6>
20027dd8:	4628      	mov	r0, r5
20027dda:	bd38      	pop	{r3, r4, r5, pc}
20027ddc:	2c02      	cmp	r4, #2
20027dde:	d153      	bne.n	20027e88 <bsp_psram1_pinmux_init+0x1b0>
20027de0:	2301      	movs	r3, #1
20027de2:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027de6:	f44f 7187 	mov.w	r1, #270	@ 0x10e
20027dea:	4620      	mov	r0, r4
20027dec:	f7fc fbae 	bl	2002454c <HAL_PIN_Set>
20027df0:	2301      	movs	r3, #1
20027df2:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027df6:	f240 110f 	movw	r1, #271	@ 0x10f
20027dfa:	2003      	movs	r0, #3
20027dfc:	f7fc fba6 	bl	2002454c <HAL_PIN_Set>
20027e00:	2301      	movs	r3, #1
20027e02:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e06:	f44f 7188 	mov.w	r1, #272	@ 0x110
20027e0a:	2004      	movs	r0, #4
20027e0c:	f7fc fb9e 	bl	2002454c <HAL_PIN_Set>
20027e10:	2301      	movs	r3, #1
20027e12:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e16:	f240 1111 	movw	r1, #273	@ 0x111
20027e1a:	2005      	movs	r0, #5
20027e1c:	f7fc fb96 	bl	2002454c <HAL_PIN_Set>
20027e20:	2301      	movs	r3, #1
20027e22:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e26:	f44f 7189 	mov.w	r1, #274	@ 0x112
20027e2a:	2009      	movs	r0, #9
20027e2c:	f7fc fb8e 	bl	2002454c <HAL_PIN_Set>
20027e30:	2301      	movs	r3, #1
20027e32:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e36:	f240 1113 	movw	r1, #275	@ 0x113
20027e3a:	200a      	movs	r0, #10
20027e3c:	f7fc fb86 	bl	2002454c <HAL_PIN_Set>
20027e40:	2301      	movs	r3, #1
20027e42:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e46:	f44f 718a 	mov.w	r1, #276	@ 0x114
20027e4a:	200b      	movs	r0, #11
20027e4c:	f7fc fb7e 	bl	2002454c <HAL_PIN_Set>
20027e50:	2301      	movs	r3, #1
20027e52:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e56:	f240 1115 	movw	r1, #277	@ 0x115
20027e5a:	200c      	movs	r0, #12
20027e5c:	f7fc fb76 	bl	2002454c <HAL_PIN_Set>
20027e60:	2301      	movs	r3, #1
20027e62:	2200      	movs	r2, #0
20027e64:	f44f 7184 	mov.w	r1, #264	@ 0x108
20027e68:	2006      	movs	r0, #6
20027e6a:	f7fc fb6f 	bl	2002454c <HAL_PIN_Set>
20027e6e:	2301      	movs	r3, #1
20027e70:	2200      	movs	r2, #0
20027e72:	f44f 7183 	mov.w	r1, #262	@ 0x106
20027e76:	2008      	movs	r0, #8
20027e78:	f7fc fb68 	bl	2002454c <HAL_PIN_Set>
20027e7c:	2301      	movs	r3, #1
20027e7e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e82:	f240 110b 	movw	r1, #267	@ 0x10b
20027e86:	e795      	b.n	20027db4 <bsp_psram1_pinmux_init+0xdc>
20027e88:	2c03      	cmp	r4, #3
20027e8a:	d154      	bne.n	20027f36 <bsp_psram1_pinmux_init+0x25e>
20027e8c:	2301      	movs	r3, #1
20027e8e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027e92:	f44f 7187 	mov.w	r1, #270	@ 0x10e
20027e96:	2002      	movs	r0, #2
20027e98:	f7fc fb58 	bl	2002454c <HAL_PIN_Set>
20027e9c:	2301      	movs	r3, #1
20027e9e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027ea2:	f240 110f 	movw	r1, #271	@ 0x10f
20027ea6:	4620      	mov	r0, r4
20027ea8:	f7fc fb50 	bl	2002454c <HAL_PIN_Set>
20027eac:	2301      	movs	r3, #1
20027eae:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027eb2:	f44f 7188 	mov.w	r1, #272	@ 0x110
20027eb6:	2004      	movs	r0, #4
20027eb8:	f7fc fb48 	bl	2002454c <HAL_PIN_Set>
20027ebc:	2301      	movs	r3, #1
20027ebe:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027ec2:	f240 1111 	movw	r1, #273	@ 0x111
20027ec6:	2005      	movs	r0, #5
20027ec8:	f7fc fb40 	bl	2002454c <HAL_PIN_Set>
20027ecc:	2301      	movs	r3, #1
20027ece:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027ed2:	f44f 7189 	mov.w	r1, #274	@ 0x112
20027ed6:	2006      	movs	r0, #6
20027ed8:	f7fc fb38 	bl	2002454c <HAL_PIN_Set>
20027edc:	2301      	movs	r3, #1
20027ede:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027ee2:	f240 1113 	movw	r1, #275	@ 0x113
20027ee6:	2007      	movs	r0, #7
20027ee8:	f7fc fb30 	bl	2002454c <HAL_PIN_Set>
20027eec:	2301      	movs	r3, #1
20027eee:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027ef2:	f44f 718a 	mov.w	r1, #276	@ 0x114
20027ef6:	2008      	movs	r0, #8
20027ef8:	f7fc fb28 	bl	2002454c <HAL_PIN_Set>
20027efc:	2301      	movs	r3, #1
20027efe:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027f02:	f240 1115 	movw	r1, #277	@ 0x115
20027f06:	2009      	movs	r0, #9
20027f08:	f7fc fb20 	bl	2002454c <HAL_PIN_Set>
20027f0c:	2301      	movs	r3, #1
20027f0e:	2200      	movs	r2, #0
20027f10:	f44f 7184 	mov.w	r1, #264	@ 0x108
20027f14:	200d      	movs	r0, #13
20027f16:	f7fc fb19 	bl	2002454c <HAL_PIN_Set>
20027f1a:	2301      	movs	r3, #1
20027f1c:	2200      	movs	r2, #0
20027f1e:	f44f 7183 	mov.w	r1, #262	@ 0x106
20027f22:	200c      	movs	r0, #12
20027f24:	f7fc fb12 	bl	2002454c <HAL_PIN_Set>
20027f28:	2301      	movs	r3, #1
20027f2a:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027f2e:	f240 110b 	movw	r1, #267	@ 0x10b
20027f32:	200a      	movs	r0, #10
20027f34:	e73f      	b.n	20027db6 <bsp_psram1_pinmux_init+0xde>
20027f36:	f04f 35ff 	mov.w	r5, #4294967295
20027f3a:	e73f      	b.n	20027dbc <bsp_psram1_pinmux_init+0xe4>
20027f3c:	2004c990 	.word	0x2004c990
20027f40:	20028354 	.word	0x20028354

Disassembly of section .l1_ret_text_bsp_psram2_pinmux_init:

20027f44 <bsp_psram2_pinmux_init>:
20027f44:	b538      	push	{r3, r4, r5, lr}
20027f46:	4c98      	ldr	r4, [pc, #608]	@ (200281a8 <bsp_psram2_pinmux_init+0x264>)
20027f48:	78a3      	ldrb	r3, [r4, #2]
20027f4a:	b90b      	cbnz	r3, 20027f50 <bsp_psram2_pinmux_init+0xc>
20027f4c:	f7ff fe92 	bl	20027c74 <bsp_psram_init_info>
20027f50:	78e3      	ldrb	r3, [r4, #3]
20027f52:	4a96      	ldr	r2, [pc, #600]	@ (200281ac <bsp_psram2_pinmux_init+0x268>)
20027f54:	5cd4      	ldrb	r4, [r2, r3]
20027f56:	0924      	lsrs	r4, r4, #4
20027f58:	2c01      	cmp	r4, #1
20027f5a:	d175      	bne.n	20028048 <bsp_psram2_pinmux_init+0x104>
20027f5c:	4623      	mov	r3, r4
20027f5e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027f62:	f44f 718f 	mov.w	r1, #286	@ 0x11e
20027f66:	200f      	movs	r0, #15
20027f68:	f7fc faf0 	bl	2002454c <HAL_PIN_Set>
20027f6c:	4623      	mov	r3, r4
20027f6e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027f72:	f240 111f 	movw	r1, #287	@ 0x11f
20027f76:	2010      	movs	r0, #16
20027f78:	f7fc fae8 	bl	2002454c <HAL_PIN_Set>
20027f7c:	4623      	mov	r3, r4
20027f7e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027f82:	f44f 7190 	mov.w	r1, #288	@ 0x120
20027f86:	2011      	movs	r0, #17
20027f88:	f7fc fae0 	bl	2002454c <HAL_PIN_Set>
20027f8c:	4623      	mov	r3, r4
20027f8e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027f92:	f240 1121 	movw	r1, #289	@ 0x121
20027f96:	2012      	movs	r0, #18
20027f98:	f7fc fad8 	bl	2002454c <HAL_PIN_Set>
20027f9c:	4623      	mov	r3, r4
20027f9e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027fa2:	f44f 7191 	mov.w	r1, #290	@ 0x122
20027fa6:	2016      	movs	r0, #22
20027fa8:	f7fc fad0 	bl	2002454c <HAL_PIN_Set>
20027fac:	4623      	mov	r3, r4
20027fae:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027fb2:	f240 1123 	movw	r1, #291	@ 0x123
20027fb6:	2017      	movs	r0, #23
20027fb8:	f7fc fac8 	bl	2002454c <HAL_PIN_Set>
20027fbc:	4623      	mov	r3, r4
20027fbe:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027fc2:	f44f 7192 	mov.w	r1, #292	@ 0x124
20027fc6:	2018      	movs	r0, #24
20027fc8:	f7fc fac0 	bl	2002454c <HAL_PIN_Set>
20027fcc:	4623      	mov	r3, r4
20027fce:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027fd2:	f240 1125 	movw	r1, #293	@ 0x125
20027fd6:	2019      	movs	r0, #25
20027fd8:	f7fc fab8 	bl	2002454c <HAL_PIN_Set>
20027fdc:	4623      	mov	r3, r4
20027fde:	f44f 7280 	mov.w	r2, #256	@ 0x100
20027fe2:	f240 1119 	movw	r1, #281	@ 0x119
20027fe6:	200e      	movs	r0, #14
20027fe8:	f7fc fab0 	bl	2002454c <HAL_PIN_Set>
20027fec:	4623      	mov	r3, r4
20027fee:	2200      	movs	r2, #0
20027ff0:	f44f 718c 	mov.w	r1, #280	@ 0x118
20027ff4:	2013      	movs	r0, #19
20027ff6:	f7fc faa9 	bl	2002454c <HAL_PIN_Set>
20027ffa:	4623      	mov	r3, r4
20027ffc:	2200      	movs	r2, #0
20027ffe:	f240 1117 	movw	r1, #279	@ 0x117
20028002:	2014      	movs	r0, #20
20028004:	f7fc faa2 	bl	2002454c <HAL_PIN_Set>
20028008:	4623      	mov	r3, r4
2002800a:	2200      	movs	r2, #0
2002800c:	f44f 718b 	mov.w	r1, #278	@ 0x116
20028010:	2015      	movs	r0, #21
20028012:	f7fc fa9b 	bl	2002454c <HAL_PIN_Set>
20028016:	4623      	mov	r3, r4
20028018:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002801c:	f44f 718d 	mov.w	r1, #282	@ 0x11a
20028020:	201a      	movs	r0, #26
20028022:	f7fc fa93 	bl	2002454c <HAL_PIN_Set>
20028026:	2500      	movs	r5, #0
20028028:	240e      	movs	r4, #14
2002802a:	2201      	movs	r2, #1
2002802c:	4620      	mov	r0, r4
2002802e:	4611      	mov	r1, r2
20028030:	f7fc fabc 	bl	200245ac <HAL_PIN_Set_DS0>
20028034:	4620      	mov	r0, r4
20028036:	2200      	movs	r2, #0
20028038:	2101      	movs	r1, #1
2002803a:	3401      	adds	r4, #1
2002803c:	f7fc facc 	bl	200245d8 <HAL_PIN_Set_DS1>
20028040:	2c1b      	cmp	r4, #27
20028042:	d1f2      	bne.n	2002802a <bsp_psram2_pinmux_init+0xe6>
20028044:	4628      	mov	r0, r5
20028046:	bd38      	pop	{r3, r4, r5, pc}
20028048:	2c02      	cmp	r4, #2
2002804a:	d153      	bne.n	200280f4 <bsp_psram2_pinmux_init+0x1b0>
2002804c:	2301      	movs	r3, #1
2002804e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20028052:	f44f 718f 	mov.w	r1, #286	@ 0x11e
20028056:	200f      	movs	r0, #15
20028058:	f7fc fa78 	bl	2002454c <HAL_PIN_Set>
2002805c:	2301      	movs	r3, #1
2002805e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20028062:	f240 111f 	movw	r1, #287	@ 0x11f
20028066:	2010      	movs	r0, #16
20028068:	f7fc fa70 	bl	2002454c <HAL_PIN_Set>
2002806c:	2301      	movs	r3, #1
2002806e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20028072:	f44f 7190 	mov.w	r1, #288	@ 0x120
20028076:	2011      	movs	r0, #17
20028078:	f7fc fa68 	bl	2002454c <HAL_PIN_Set>
2002807c:	2301      	movs	r3, #1
2002807e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20028082:	f240 1121 	movw	r1, #289	@ 0x121
20028086:	2012      	movs	r0, #18
20028088:	f7fc fa60 	bl	2002454c <HAL_PIN_Set>
2002808c:	2301      	movs	r3, #1
2002808e:	f44f 7280 	mov.w	r2, #256	@ 0x100
20028092:	f44f 7191 	mov.w	r1, #290	@ 0x122
20028096:	2016      	movs	r0, #22
20028098:	f7fc fa58 	bl	2002454c <HAL_PIN_Set>
2002809c:	2301      	movs	r3, #1
2002809e:	f44f 7280 	mov.w	r2, #256	@ 0x100
200280a2:	f240 1123 	movw	r1, #291	@ 0x123
200280a6:	2017      	movs	r0, #23
200280a8:	f7fc fa50 	bl	2002454c <HAL_PIN_Set>
200280ac:	2301      	movs	r3, #1
200280ae:	f44f 7280 	mov.w	r2, #256	@ 0x100
200280b2:	f44f 7192 	mov.w	r1, #292	@ 0x124
200280b6:	2018      	movs	r0, #24
200280b8:	f7fc fa48 	bl	2002454c <HAL_PIN_Set>
200280bc:	2301      	movs	r3, #1
200280be:	f44f 7280 	mov.w	r2, #256	@ 0x100
200280c2:	f240 1125 	movw	r1, #293	@ 0x125
200280c6:	2019      	movs	r0, #25
200280c8:	f7fc fa40 	bl	2002454c <HAL_PIN_Set>
200280cc:	2301      	movs	r3, #1
200280ce:	2200      	movs	r2, #0
200280d0:	f44f 718c 	mov.w	r1, #280	@ 0x118
200280d4:	2013      	movs	r0, #19
200280d6:	f7fc fa39 	bl	2002454c <HAL_PIN_Set>
200280da:	2301      	movs	r3, #1
200280dc:	2200      	movs	r2, #0
200280de:	f44f 718b 	mov.w	r1, #278	@ 0x116
200280e2:	2015      	movs	r0, #21
200280e4:	f7fc fa32 	bl	2002454c <HAL_PIN_Set>
200280e8:	2301      	movs	r3, #1
200280ea:	f44f 7280 	mov.w	r2, #256	@ 0x100
200280ee:	f240 111b 	movw	r1, #283	@ 0x11b
200280f2:	e795      	b.n	20028020 <bsp_psram2_pinmux_init+0xdc>
200280f4:	2c03      	cmp	r4, #3
200280f6:	d154      	bne.n	200281a2 <bsp_psram2_pinmux_init+0x25e>
200280f8:	2301      	movs	r3, #1
200280fa:	f44f 7280 	mov.w	r2, #256	@ 0x100
200280fe:	f44f 718f 	mov.w	r1, #286	@ 0x11e
20028102:	200f      	movs	r0, #15
20028104:	f7fc fa22 	bl	2002454c <HAL_PIN_Set>
20028108:	2301      	movs	r3, #1
2002810a:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002810e:	f240 111f 	movw	r1, #287	@ 0x11f
20028112:	2010      	movs	r0, #16
20028114:	f7fc fa1a 	bl	2002454c <HAL_PIN_Set>
20028118:	2301      	movs	r3, #1
2002811a:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002811e:	f44f 7190 	mov.w	r1, #288	@ 0x120
20028122:	2011      	movs	r0, #17
20028124:	f7fc fa12 	bl	2002454c <HAL_PIN_Set>
20028128:	2301      	movs	r3, #1
2002812a:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002812e:	f240 1121 	movw	r1, #289	@ 0x121
20028132:	2012      	movs	r0, #18
20028134:	f7fc fa0a 	bl	2002454c <HAL_PIN_Set>
20028138:	2301      	movs	r3, #1
2002813a:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002813e:	f44f 7191 	mov.w	r1, #290	@ 0x122
20028142:	2014      	movs	r0, #20
20028144:	f7fc fa02 	bl	2002454c <HAL_PIN_Set>
20028148:	2301      	movs	r3, #1
2002814a:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002814e:	f240 1123 	movw	r1, #291	@ 0x123
20028152:	2015      	movs	r0, #21
20028154:	f7fc f9fa 	bl	2002454c <HAL_PIN_Set>
20028158:	2301      	movs	r3, #1
2002815a:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002815e:	f44f 7192 	mov.w	r1, #292	@ 0x124
20028162:	2016      	movs	r0, #22
20028164:	f7fc f9f2 	bl	2002454c <HAL_PIN_Set>
20028168:	2301      	movs	r3, #1
2002816a:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002816e:	f240 1125 	movw	r1, #293	@ 0x125
20028172:	2017      	movs	r0, #23
20028174:	f7fc f9ea 	bl	2002454c <HAL_PIN_Set>
20028178:	2301      	movs	r3, #1
2002817a:	2200      	movs	r2, #0
2002817c:	f44f 718c 	mov.w	r1, #280	@ 0x118
20028180:	201a      	movs	r0, #26
20028182:	f7fc f9e3 	bl	2002454c <HAL_PIN_Set>
20028186:	2301      	movs	r3, #1
20028188:	2200      	movs	r2, #0
2002818a:	f44f 718b 	mov.w	r1, #278	@ 0x116
2002818e:	2019      	movs	r0, #25
20028190:	f7fc f9dc 	bl	2002454c <HAL_PIN_Set>
20028194:	2301      	movs	r3, #1
20028196:	f44f 7280 	mov.w	r2, #256	@ 0x100
2002819a:	f240 111b 	movw	r1, #283	@ 0x11b
2002819e:	2018      	movs	r0, #24
200281a0:	e73f      	b.n	20028022 <bsp_psram2_pinmux_init+0xde>
200281a2:	f04f 35ff 	mov.w	r5, #4294967295
200281a6:	e73f      	b.n	20028028 <bsp_psram2_pinmux_init+0xe4>
200281a8:	2004c990 	.word	0x2004c990
200281ac:	20028350 	.word	0x20028350

Disassembly of section .l1_ret_text_HAL_EFUSE_Extract:

200281b0 <HAL_EFUSE_Extract>:
200281b0:	e92d 41f0 	stmdb	sp!, {r4, r5, r6, r7, r8, lr}
200281b4:	2800      	cmp	r0, #0
200281b6:	d041      	beq.n	2002823c <HAL_EFUSE_Extract+0x8c>
200281b8:	2a00      	cmp	r2, #0
200281ba:	d03f      	beq.n	2002823c <HAL_EFUSE_Extract+0x8c>
200281bc:	18cc      	adds	r4, r1, r3
200281be:	f5b4 7f80 	cmp.w	r4, #256	@ 0x100
200281c2:	dc3b      	bgt.n	2002823c <HAL_EFUSE_Extract+0x8c>
200281c4:	2400      	movs	r4, #0
200281c6:	46a4      	mov	ip, r4
200281c8:	094e      	lsrs	r6, r1, #5
200281ca:	1ddd      	adds	r5, r3, #7
200281cc:	f850 7026 	ldr.w	r7, [r0, r6, lsl #2]
200281d0:	f001 011f 	and.w	r1, r1, #31
200281d4:	f3c5 05cf 	ubfx	r5, r5, #3, #16
200281d8:	42a5      	cmp	r5, r4
200281da:	d807      	bhi.n	200281ec <HAL_EFUSE_Extract+0x3c>
200281dc:	2400      	movs	r4, #0
200281de:	46a6      	mov	lr, r4
200281e0:	46a4      	mov	ip, r4
200281e2:	459c      	cmp	ip, r3
200281e4:	d106      	bne.n	200281f4 <HAL_EFUSE_Extract+0x44>
200281e6:	4618      	mov	r0, r3
200281e8:	e8bd 81f0 	ldmia.w	sp!, {r4, r5, r6, r7, r8, pc}
200281ec:	f802 c004 	strb.w	ip, [r2, r4]
200281f0:	3401      	adds	r4, #1
200281f2:	e7f1      	b.n	200281d8 <HAL_EFUSE_Extract+0x28>
200281f4:	fa27 f501 	lsr.w	r5, r7, r1
200281f8:	3101      	adds	r1, #1
200281fa:	f812 800e 	ldrb.w	r8, [r2, lr]
200281fe:	b289      	uxth	r1, r1
20028200:	f005 0501 	and.w	r5, r5, #1
20028204:	2920      	cmp	r1, #32
20028206:	fa05 f504 	lsl.w	r5, r5, r4
2002820a:	bf08      	it	eq
2002820c:	3601      	addeq	r6, #1
2002820e:	ea45 0508 	orr.w	r5, r5, r8
20028212:	f104 0401 	add.w	r4, r4, #1
20028216:	b2a4      	uxth	r4, r4
20028218:	f802 500e 	strb.w	r5, [r2, lr]
2002821c:	bf02      	ittt	eq
2002821e:	b2b6      	uxtheq	r6, r6
20028220:	2100      	moveq	r1, #0
20028222:	f850 7026 	ldreq.w	r7, [r0, r6, lsl #2]
20028226:	2c08      	cmp	r4, #8
20028228:	bf04      	itt	eq
2002822a:	f10e 0401 	addeq.w	r4, lr, #1
2002822e:	fa1f fe84 	uxtheq.w	lr, r4
20028232:	f10c 0c01 	add.w	ip, ip, #1
20028236:	bf08      	it	eq
20028238:	2400      	moveq	r4, #0
2002823a:	e7d2      	b.n	200281e2 <HAL_EFUSE_Extract+0x32>
2002823c:	2300      	movs	r3, #0
2002823e:	e7d2      	b.n	200281e6 <HAL_EFUSE_Extract+0x36>

Disassembly of section .l1_ret_text_HAL_Set_backup:

20028240 <HAL_Set_backup>:
20028240:	4b01      	ldr	r3, [pc, #4]	@ (20028248 <HAL_Set_backup+0x8>)
20028242:	f843 1020 	str.w	r1, [r3, r0, lsl #2]
20028246:	4770      	bx	lr
20028248:	500cb030 	.word	0x500cb030

Disassembly of section .l1_ret_text_HAL_Get_backup:

2002824c <HAL_Get_backup>:
2002824c:	4b01      	ldr	r3, [pc, #4]	@ (20028254 <HAL_Get_backup+0x8>)
2002824e:	f853 0020 	ldr.w	r0, [r3, r0, lsl #2]
20028252:	4770      	bx	lr
20028254:	500cb030 	.word	0x500cb030

Disassembly of section .l1_ret_text_HAL_PMU_SET_HXT_CBANK:

20028258 <HAL_PMU_SET_HXT_CBANK>:
20028258:	4a02      	ldr	r2, [pc, #8]	@ (20028264 <HAL_PMU_SET_HXT_CBANK+0xc>)
2002825a:	6ed3      	ldr	r3, [r2, #108]	@ 0x6c
2002825c:	f360 531d 	bfi	r3, r0, #20, #10
20028260:	66d3      	str	r3, [r2, #108]	@ 0x6c
20028262:	4770      	bx	lr
20028264:	500ca000 	.word	0x500ca000

Disassembly of section .l1_ret_text_HAL_PMU_GetHpsysVoutRef:

20028268 <HAL_PMU_GetHpsysVoutRef>:
20028268:	4b04      	ldr	r3, [pc, #16]	@ (2002827c <HAL_PMU_GetHpsysVoutRef+0x14>)
2002826a:	781a      	ldrb	r2, [r3, #0]
2002826c:	b122      	cbz	r2, 20028278 <HAL_PMU_GetHpsysVoutRef+0x10>
2002826e:	b118      	cbz	r0, 20028278 <HAL_PMU_GetHpsysVoutRef+0x10>
20028270:	78db      	ldrb	r3, [r3, #3]
20028272:	7003      	strb	r3, [r0, #0]
20028274:	2000      	movs	r0, #0
20028276:	4770      	bx	lr
20028278:	2001      	movs	r0, #1
2002827a:	4770      	bx	lr
2002827c:	2004ca9c 	.word	0x2004ca9c

Disassembly of section .l1_ret_text_HAL_PMU_GetHpsysVoutRef2:

20028280 <HAL_PMU_GetHpsysVoutRef2>:
20028280:	4b04      	ldr	r3, [pc, #16]	@ (20028294 <HAL_PMU_GetHpsysVoutRef2+0x14>)
20028282:	781a      	ldrb	r2, [r3, #0]
20028284:	b122      	cbz	r2, 20028290 <HAL_PMU_GetHpsysVoutRef2+0x10>
20028286:	b118      	cbz	r0, 20028290 <HAL_PMU_GetHpsysVoutRef2+0x10>
20028288:	7b5b      	ldrb	r3, [r3, #13]
2002828a:	7003      	strb	r3, [r0, #0]
2002828c:	2000      	movs	r0, #0
2002828e:	4770      	bx	lr
20028290:	2001      	movs	r0, #1
20028292:	4770      	bx	lr
20028294:	2004ca9c 	.word	0x2004ca9c

Disassembly of section .l1_ret_text_HAL_PMU_ConfigPeriLdo:

20028298 <HAL_PMU_ConfigPeriLdo>:
20028298:	2810      	cmp	r0, #16
2002829a:	b510      	push	{r4, lr}
2002829c:	d823      	bhi.n	200282e6 <HAL_PMU_ConfigPeriLdo+0x4e>
2002829e:	4b13      	ldr	r3, [pc, #76]	@ (200282ec <HAL_PMU_ConfigPeriLdo+0x54>)
200282a0:	40c3      	lsrs	r3, r0
200282a2:	07db      	lsls	r3, r3, #31
200282a4:	d51f      	bpl.n	200282e6 <HAL_PMU_ConfigPeriLdo+0x4e>
200282a6:	2900      	cmp	r1, #0
200282a8:	bf0c      	ite	eq
200282aa:	2104      	moveq	r1, #4
200282ac:	2101      	movne	r1, #1
200282ae:	4081      	lsls	r1, r0
200282b0:	b158      	cbz	r0, 200282ca <HAL_PMU_ConfigPeriLdo+0x32>
200282b2:	2305      	movs	r3, #5
200282b4:	fa03 f000 	lsl.w	r0, r3, r0
200282b8:	4c0d      	ldr	r4, [pc, #52]	@ (200282f0 <HAL_PMU_ConfigPeriLdo+0x58>)
200282ba:	6e23      	ldr	r3, [r4, #96]	@ 0x60
200282bc:	ea23 0300 	bic.w	r3, r3, r0
200282c0:	430b      	orrs	r3, r1
200282c2:	6623      	str	r3, [r4, #96]	@ 0x60
200282c4:	b952      	cbnz	r2, 200282dc <HAL_PMU_ConfigPeriLdo+0x44>
200282c6:	2000      	movs	r0, #0
200282c8:	bd10      	pop	{r4, pc}
200282ca:	4b0a      	ldr	r3, [pc, #40]	@ (200282f4 <HAL_PMU_ConfigPeriLdo+0x5c>)
200282cc:	781b      	ldrb	r3, [r3, #0]
200282ce:	b91b      	cbnz	r3, 200282d8 <HAL_PMU_ConfigPeriLdo+0x40>
200282d0:	207d      	movs	r0, #125	@ 0x7d
200282d2:	f041 0170 	orr.w	r1, r1, #112	@ 0x70
200282d6:	e7ef      	b.n	200282b8 <HAL_PMU_ConfigPeriLdo+0x20>
200282d8:	2005      	movs	r0, #5
200282da:	e7ed      	b.n	200282b8 <HAL_PMU_ConfigPeriLdo+0x20>
200282dc:	f44f 707a 	mov.w	r0, #1000	@ 0x3e8
200282e0:	f7f9 fbd3 	bl	20021a8a <HAL_Delay_us>
200282e4:	e7ef      	b.n	200282c6 <HAL_PMU_ConfigPeriLdo+0x2e>
200282e6:	2001      	movs	r0, #1
200282e8:	e7ee      	b.n	200282c8 <HAL_PMU_ConfigPeriLdo+0x30>
200282ea:	bf00      	nop
200282ec:	00010101 	.word	0x00010101
200282f0:	500ca000 	.word	0x500ca000
200282f4:	2004ca9c 	.word	0x2004ca9c

Disassembly of section .l1_ret_text_BSP_HxtCbank_Config:

200282f8 <BSP_HxtCbank_Config>:
200282f8:	b5f8      	push	{r3, r4, r5, r6, r7, lr}
200282fa:	4607      	mov	r7, r0
200282fc:	2000      	movs	r0, #0
200282fe:	f7fc fa0f 	bl	20024720 <HAL_RCC_HCPU_GetClockSrc>
20028302:	2100      	movs	r1, #0
20028304:	4604      	mov	r4, r0
20028306:	4608      	mov	r0, r1
20028308:	f7fc fad0 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
2002830c:	f7fc fa3a 	bl	20024784 <HAL_RCC_HCPU_GetDLL1Freq>
20028310:	4606      	mov	r6, r0
20028312:	f7fc fa49 	bl	200247a8 <HAL_RCC_HCPU_GetDLL2Freq>
20028316:	4605      	mov	r5, r0
20028318:	4638      	mov	r0, r7
2002831a:	f7ff ff9d 	bl	20028258 <HAL_PMU_SET_HXT_CBANK>
2002831e:	2000      	movs	r0, #0
20028320:	f7f9 fbb3 	bl	20021a8a <HAL_Delay_us>
20028324:	2028      	movs	r0, #40	@ 0x28
20028326:	f7f9 fbb0 	bl	20021a8a <HAL_Delay_us>
2002832a:	f7fc fa8b 	bl	20024844 <HAL_RCC_HCPU_DisableDLL1>
2002832e:	f7fc fa91 	bl	20024854 <HAL_RCC_HCPU_DisableDLL2>
20028332:	4630      	mov	r0, r6
20028334:	f7fc fa7e 	bl	20024834 <HAL_RCC_HCPU_EnableDLL1>
20028338:	4628      	mov	r0, r5
2002833a:	f7fc fa7f 	bl	2002483c <HAL_RCC_HCPU_EnableDLL2>
2002833e:	4621      	mov	r1, r4
20028340:	2000      	movs	r0, #0
20028342:	f7fc fab3 	bl	200248ac <HAL_RCC_HCPU_ClockSelect>
20028346:	e8bd 40f8 	ldmia.w	sp!, {r3, r4, r5, r6, r7, lr}
2002834a:	2000      	movs	r0, #0
2002834c:	f7f9 bb9d 	b.w	20021a8a <HAL_Delay_us>
