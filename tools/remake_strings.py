"""Remake metinlerini data/lang/extra_tr.tsv ve extra_en.tsv dosyalarına ekler (diğer diller İngilizceye düşer)."""
import sys
from pathlib import Path
D = {}
def add(k, tr, en): D[k] = (tr, en)
def lst(k, items):
    for i, (tr, en) in enumerate(items): add(f"{k}.{i}", tr, en)

# ── istemler ve mesajlar
for k, tr, en in [
 ("p_drawer","Çekmeceyi aç","Open drawer"),("p_chest","Sandığı aç","Open chest"),("p_cabinet","Dolabı aç","Open cabinet"),("p_take","Al","Take"),
 ("p_hide","Saklan","Hide"),("p_door","Kapıyı dene","Try the door"),("p_note","Notu oku","Read note"),("p_ring","Yüzüğe bak","Look at the ring"),
 ("p_lantern","Feneri yak","Light the lantern"),("p_brazier","Mangalı yak","Light the brazier"),("p_man","Yaralıyla konuş","Talk to the wounded man"),
 ("p_pod","Düşen küreye dokun","Touch the fallen sphere"),("p_coffin","Tabuta yaklaş","Approach the coffin"),("p_gold","Sandığı aç","Open the chest"),
 ("needLanterns","Kapı kilitli. Üç yol fenerini yakmadan yol açılmaz.","The gate is locked. The road will not open until all three lanterns burn."),
 ("needHalves","Mahzen kapısı kilitli. Anahtarın iki yarısını bulmalısın.","The crypt door is locked. You need both halves of the key."),
 ("needBraziers","Mühür kırılmadı. Üç mangalı yakmalısın.","The seal is unbroken. Light all three braziers."),
 ("lanternLit","Fener yandı","Lantern lit"),("brazierLit","Mangal yandı","Brazier lit"),
 ("lanternsAllT","YOL AÇILDI","THE ROAD OPENS"),("lanternsAll","Üç fener de yandı. Köy yolunun kapısı artık açılabilir. Ama ışık, Gulyabani'nin de dikkatini çekti!","All three lanterns burn. The village gate can be opened now. But the light has drawn the Gulyabani's attention!"),
 ("braziersAllT","MÜHÜR KIRILDI","THE SEAL BREAKS"),("braziersAll","Üç mangal yandı. Tabut odasının ve çıkış merdiveninin kilidi çözüldü. İn sarsıldı!","Three braziers burn. The coffin chamber and the exit stairs are unlocked. The lair trembles!"),
 ("manSavedT","YARALI ADAM","THE WOUNDED MAN"),("manSaved","Gaz yağını yarasına döktün. 'Sağ ol... Yolun sonunda bekleyeceğim,' dedi.","You poured oil over his wound. 'Thank you... I will wait at the end of the road,' he said."),
 ("manLeftT","VİCDAN","CONSCIENCE"),("manLeft","Arkanı döndün. Onun nefesi karanlıkta kayboldu.","You turned your back. His breathing faded into the dark."),
 ("goldTaken","Altınlar cebinde. Biri seni izliyor!","The gold is in your pocket. Something is watching you!"),
 ("ringTaken","Yüzüğü aldın. Toprak titredi: Gulyabani öfkeyle uğuldadı!","You took the ring. The earth shook, and the Gulyabani howled with rage!"),
 ("halvesDone","İki yarım birleşti: mahzen anahtarı!","The halves fit together: the crypt key!"),
 ("it_battery","GAZ YAĞI","LAMP OIL"),("it_battery_d","Dolu bir gaz yağı bidonu. Fenerin için ya da başka bir şey için.","A full can of lamp oil. For your lantern, or for something else."),
 ("it_half_a","ANAHTAR YARISI (A)","KEY HALF (A)"),("it_half_a_d","Kırık bir demir anahtarın tutacak kısmı. Diğer yarısı olmadan işe yaramaz.","The handle of a broken iron key. Useless without the other half."),
 ("it_half_b","ANAHTAR YARISI (B)","KEY HALF (B)"),("it_half_b_d","Anahtarın dişli kısmı. Diğer yarıyla birleşirse mahzenin kapısını açar.","The toothed end of a key. Joined to the other half it opens the crypt."),
 ("it_amulet_a","TILSIM PARÇASI (I)","AMULET PIECE (I)"),("it_amulet_a_d","Yeşil taşlı eski bir tılsımın parçası. Soğuk ve sessiz titriyor.","A piece of an old amulet with a green stone. It hums, cold and quiet."),
 ("it_amulet_b","TILSIM PARÇASI (II)","AMULET PIECE (II)"),("it_amulet_b_d","Tılsımın ikinci parçası. Birinciyle yan yana gelince ısınıyor.","The second piece of the amulet. It warms when brought near the first."),
 ("it_amulet_c","TILSIM PARÇASI (III)","AMULET PIECE (III)"),("it_amulet_c_d","Tılsımın üçüncü parçası. Üçü bir araya gelirse bir şeyi mühürleyebilir.","The third piece. Together, the three could seal something away."),
 ("hudAmulet","Tılsım","Amulet"),("creditsThanks","ÖZEL TEŞEKKÜR","SPECIAL THANKS"),
 ("obj_lanterns","Yol fenerleri","Road lanterns"),("obj_gate","Köy yolu kapısına git","Go to the village gate"),("obj_halves","Mahzen anahtarı yarımları","Crypt key halves"),
 ("obj_crypt","Mahzen kapısına git","Go to the crypt door"),("obj_braziers","Mangallar","Braziers"),("obj_final","Tabuta git ya da çık","Go to the coffin, or leave"),
 ("loadSubCh3","Orman","The Forest"),("loadSubCh4","Terk Edilmiş Köy","The Abandoned Village"),("loadSubCh5","Gulyabani'nin İni","The Gulyabani's Lair"),
 ("loadHint3","Yol fenerlerini yak. Ağaçların gölgesinde kal; açık yolda koşma.","Light the road lanterns. Stay in the shadow of the trees."),
 ("loadHint4","Mahzen anahtarının iki yarısını bul. Evlerin içi ormandan daha güvenli sayılmaz.","Find both halves of the crypt key. The houses are no safer than the forest."),
 ("loadHint5","Üç mangalı yak. Sonra kararını ver: kaç, yak, mühürle... ya da onun yerine geç.","Light the three braziers. Then decide: flee, burn, seal... or take his place."),
 ("m_chapters","BÖLÜMLER","CHAPTERS"),("m_endings","SONLAR","ENDINGS"),("m_ach","BAŞARIMLAR","ACHIEVEMENTS"),
 ("chapters_hint","Bir bölümü, o bölüme ilk girdiğin andaki tercihlerinle yeniden oynayabilirsin. Farklı kararlar farklı sonlara götürür.","Replay a chapter with the choices you had when you first entered it. Different decisions lead to different endings."),
 ("endLabel","SON","ENDING"),("sum_man","Yaralı adam","The wounded man"),("sum_man_saved","kurtarıldı","saved"),("sum_man_left","bırakıldı","abandoned"),("sum_man_none","hiç karşılaşılmadı","never met"),
 ("sum_ring","Mezardaki yüzük","The grave ring"),("sum_gold","Muhtarın altını","The headman's gold"),("sum_taken","alındı","taken"),("sum_nottaken","dokunulmadı","left alone"),
 ("sum_amulet","Tılsım parçaları","Amulet pieces"),("sum_notes","Okunan notlar","Notes read"),("sum_found","Bulunan sonlar","Endings found"),
 ("sum_replay","Her karar sonu değiştirir. Bölümler menüsünden önceki bir bölümü yeniden oynayıp farklı tercihler dene.","Every decision changes the ending. Replay an earlier chapter from the Chapters menu and choose differently."),
 ("ach_unlocked","BAŞARIM AÇILDI","ACHIEVEMENT UNLOCKED"),
 ("c_man","Ağaca yaslanmış yaralı bir adam; bacağı bir kapanda sıkışmış. 'Lütfen... gaz yağın varsa yarama dök, yürüyebilirim.'","A wounded man leans against a tree, his leg caught in a trap. 'Please... if you have lamp oil, pour it on the wound. I can walk again.'"),
 ("c_gold","Muhtarın sandığı, gün ışığı gibi parlayan altınla dolu. Ama defterler bu altının lanetli olduğunu yazıyor.","The headman's chest is full of gleaming gold. But the records say the gold is cursed."),
 ("c_ring","Toprağın kenarında kırmızı taşlı bir yüzük parlıyor. Mezara ait olduğu belli.","A ring with a red stone glints at the edge of the earth. It plainly belongs to the grave."),
 ("c_coffin","Taş tabutun üstünde üç oyuk var, kapağın altından hırıltı geliyor... Kararını ver.","Three hollows mark the stone coffin, and a rasp comes from beneath the lid... Decide."),
 ("c_exit","Çıkışa vardın. Beynindeki çip zonkluyor; gökyüzünde cyan bir ışık titriyor.","You reach the exit. The chip in your head throbs, and a cyan light flickers in the sky."),
 ("o_man_help","Yardım et (1 gaz yağı harcanır)","Help him (uses 1 lamp oil)"),("o_man_leave","Onu bırak","Leave him"),("o_back","Vazgeç","Never mind"),("o_need_oil","gaz yağın yok","no lamp oil"),
 ("o_gold_take","Altınları al","Take the gold"),("o_gold_leave","Dokunma","Leave it"),("o_ring_take","Yüzüğü al","Take the ring"),("o_ring_leave","Dokunma","Leave it"),
 ("o_cof_seal","Tılsımı yerleştir ve mühürle","Set the amulet and seal it"),("o_cof_burn","Kemikleri yak (2 gaz yağı)","Burn the bones (2 lamp oil)"),("o_cof_ring","Yüzüğü parmağına tak","Put the ring on"),
 ("o_need0","üç tılsım parçası gerekir","needs three amulet pieces"),("o_need1","2 gaz yağı gerekir","needs 2 lamp oil"),("o_need2","yüzüğün yok","you have no ring"),
 ("o_exit_road","Köy yoluna çık","Take the village road"),("o_exit_chip","Çipin sinyalini izle","Follow the chip's signal"),
 ("rb_from","ÇİPTEN MESAJ  ·  gönderen: bilinmiyor","MESSAGE FROM THE CHIP  ·  sender unknown"),
 ("rb_msg","Dostum, uzaylılar tarafından kaçırıldın ve sana çip taktılar. İşte git, boss'u öldür. Daha sonra beni bul, bana haber ver.","Buddy, the aliens abducted you and put a chip in you. Go on, kill the boss. Then find me and let me know."),
 ("rb_keys","WASD: hareket  ·  Fare: nişan  ·  Sol tık / SPACE: ateş  ·  SHIFT: koş  ·  ESC: kaç","WASD: move  ·  Mouse: aim  ·  Left click / SPACE: fire  ·  SHIFT: run  ·  ESC: flee"),
 ("rb_win","BOSS ÖLDÜ","BOSS DEAD"),("rb_win2","Oyun bitti. Öyle basit bir oyundu.\n\nŞimdi git, onu bul ve haber ver.","The game is over. It was that simple a game.\n\nNow go find him and tell him."),
 ("rb_hp","CAN","HP"),("rb_wave","DALGA","WAVE"),("rb_dead","ÖLDÜN","YOU DIED"),("rb_exit","Kaç ve geri dön","Flee and go back"),
 ("rb_backT","ÇİP SUSTU","THE CHIP FALLS SILENT"),("rb_back","Boss öldü, çip sustu. Ama içinde küçük bir sinyal hâlâ yanıp sönüyor... Çıkışa vardığında onu bir kez daha dinleyebilirsin.","The boss is dead and the chip is quiet. But a tiny signal still blinks inside... you may listen to it once more when you reach the exit."),
 ("rb_fled","Çipin sesi kesildi. Düşen küre hâlâ orada.","The chip goes quiet. The fallen sphere is still there."),
]: add(k, tr, en)

lst("ch2To3", [("Demir kapı ardına kadar açıldı. Ama dışarısı kurtuluş değildi.","The iron gate swung wide. But outside was no salvation."),
 ("Konağın arkasında sonsuz bir orman uzanıyordu: ay ışığı, ıslak yapraklar, çürümüş dallar.","Behind the mansion lay an endless forest: moonlight, wet leaves, rotting branches."),
 ("Gulyabani'nin uğultusu artık bahçeden değil, ağaçların arasından geliyordu. O, ormanı senden iyi biliyordu.","The Gulyabani's drone came not from the garden now but from between the trees. It knew this forest better than you."),
 ("Köye giden yol karanlıkta kaybolmuştu. Yol fenerlerini yakmadan çıkış yok.","The road to the village was lost in darkness. Without the road lanterns there is no way out.")])
lst("ch3To4", [("Üçüncü fener yandı. Ağaçlar çekildi ve eski köy yolunun taşları göründü.","The third lantern caught. The trees drew back and the stones of the old village road appeared."),
 ("Uzakta çatıları çökmüş evler... Bu köyü kimse bırakıp gitmemişti; köy bir gecede boşalmıştı.","In the distance, houses with fallen roofs... No one had left this village. It had emptied in a single night."),
 ("Rüzgârın içinde kendi adını duydun.","In the wind, you heard your own name.")])
lst("ch3ToMan", [("Yaralı adamın fısıltısı kulağında kaldı: 'Yolun sonunda bekleyeceğim.'","The wounded man's whisper stayed in your ear: 'I will wait at the end of the road.'")])
lst("ch4To5", [("Mahzenin demir kapısı gıcırdadı. Aşağıdan soğuk, toprak ve eski mum kokusu yükseldi.","The crypt's iron door groaned. Cold, earth and old tallow rose from below."),
 ("Taş basamaklar karanlığa iniyordu. Duvarlarda yüzlerce el izi vardı; hepsi aşağıya doğru sürünmüştü.","Stone steps descended into darkness. Hundreds of handprints on the walls, all dragged downward."),
 ("Burası Gulyabani'nin yuvasıydı. Ve o seni beklemiyordu... evindeydi.","This was the Gulyabani's lair. And it was not waiting for you... it was at home.")])
lst("ch3NoteLore", [("★ AVCININ DEFTERİ ★\n'Ormanda üç yol feneri vardı; köylüler akşamları yakardı. Yakmayı bıraktıkları gün Gulyabani yoldan geçmeye başladı.'","★ THE HUNTER'S LOG ★\n'There were three road lanterns; the villagers lit them every dusk. The day they stopped, the Gulyabani began to walk the road.'"),
 ("★ DÜŞEN KÜRE ★\nKuzeydoğu köşede gökten bir top düşmüş. Köylüler 'Robalien' dedi. Dokunanın başına tuhaf şeyler geliyormuş...","★ THE FALLEN SPHERE ★\nIn the north-east corner a ball fell from the sky. The villagers called it 'Robalien'. Strange things happen to whoever touches it..."),
 ("★ YARALININ CEBİNDEN ★\n'Kapana düştüm, kimse gelmiyor. Biri gelirse yardım etsin; karanlıkta yalnız kalan hep o şeyin ilk lokması olur.'","★ FROM THE WOUNDED MAN'S POCKET ★\n'Caught in a trap, nobody comes. If someone does, let them help; whoever is left alone in the dark is always its first meal.'")])
lst("ch4NoteLore", [("★ MUHTARIN MÜHRÜ ★\n'Gulyabani'nin yüzüğünü mezardan çıkaran hazine avcıları köyü bu yüzden kaybetti. Mezara dokunan geri döner.'","★ THE HEADMAN'S SEAL ★\n'The treasure hunters who took the ring from the Gulyabani's grave lost the village for it. Whoever touches a grave comes back.'"),
 ("★ İMAMIN NOTU ★\n'Tılsımın üç parçası var: biri ormanda, ikisi köyde. Üçü bir araya gelirse mühürleyebilirsin. Ama ona saygı göstermeden olmaz.'","★ THE IMAM'S NOTE ★\n'The amulet has three pieces: one in the forest, two in the village. Together they can seal it. But not without respect.'"),
 ("★ KÖY DEFTERİ ★\n'Muhtarın sandığındaki altın lanetli. Kim alırsa, o gece Gulyabani onun izini sürer.'","★ VILLAGE RECORD ★\n'The gold in the headman's chest is cursed. Whoever takes it, the Gulyabani tracks that night.'")])
lst("ch5NoteLore", [("★ DUVARDAKİ YAZI ★\n'Dört yol: Kaç. Yak. Mühürle. Ya da onun yerine geç. Yüzüğü takan kendini bekçi sanır.'","★ WRITING ON THE WALL ★\n'Four roads: Flee. Burn. Seal. Or take his place. Whoever wears the ring thinks himself a guardian.'"),
 ("★ SON SAYFA ★\n'Huzura kavuşması için: tılsımın tamamı, merhametin kanıtı ve hiçbir şeyin çalınmamış olması. Geçmişi bilmeyen de başaramaz.'","★ THE LAST PAGE ★\n'For him to rest: the whole amulet, proof of mercy, and nothing stolen. And whoever does not know the past will fail.'")])

E = {
 "escape": ("KAÇIŞ","ESCAPE","Hiçbir şeyi değiştirmeden inden çık.","Leave the lair without changing anything.",
  [("Merdivenleri koşarak çıktın. Soğuk hava yüzüne çarptı.","You ran up the stairs. Cold air struck your face."),("Arkanda inin kapısı kapandı. Gulyabani uğuldadı ama peşinden gelmedi.","The lair door slammed behind you. The Gulyabani howled but did not follow."),("Hayatta kaldın. Peki ya geride bıraktıkların?","You survived. But what about what you left behind?"),("Bu gece bitti. Ama o hâlâ orada.","The night is over. But it is still down there.")]),
 "alone": ("YALNIZ KURTULUŞ","ALONE","Yaralı adamı ormanda bırakıp çık.","Abandon the wounded man in the forest and escape.",
  [("Merdivenleri çıktın. Ormanda bıraktığın adamın nefesini hatırladın.","You climbed the stairs. You remembered the breathing of the man you left in the forest."),("Sabaha kadar yürüdün. Köye ulaştığında kimseye ne olduğunu anlatmadın.","You walked until dawn. Back in civilisation you told no one what happened."),("Her gece rüzgârda adını duyuyorsun. Bu kez o değil, vicdanın.","Every night you hear your name in the wind. This time it is not him. It is your conscience."),("Sağ kaldın ama yalnızsın.","You lived. But you are alone.")]),
 "two": ("İKİ CAN","TWO SURVIVORS","Yaralı adamı kurtar ve birlikte çık.","Save the wounded man and escape together.",
  [("Merdivenin başında onu buldun: yaralı adam, bacağı sarılı, elinde senin verdiğin gaz yağıyla yanan bir fener.","You found him at the top of the stairs: the wounded man, his leg bound, a lantern burning on the oil you gave him."),("'Bırakmadın beni,' dedi. 'Ben de seni bırakmam.'","'You did not leave me,' he said. 'I will not leave you.'"),("Omuz omuza, sabahın ilk ışığına doğru yürüdünüz.","Shoulder to shoulder, you walked toward the first light of morning."),("İki kişi girdi, iki kişi çıktı. Bu konakta bu çok nadir görülür.","Two went in, two came out. In this house that is a rare thing.")]),
 "greed": ("AÇGÖZLÜLÜK","GREED","Muhtarın altınlarını al ve kaç.","Take the headman's gold and run.",
  [("Cebindeki altınlar ağırdı; her adımda şıngırdadı. Yine de kaçtın.","The gold in your pockets was heavy and clinked with every step. Still, you escaped."),("Evde altınları saymaya başladığın gece kapının dışında ağır bir nefes duydun.","The night you began counting the gold at home, you heard heavy breathing outside the door."),("Gulyabani, çalınan her şeyin izini sürer.","The Gulyabani tracks everything that is stolen."),("Altınlar hâlâ parlıyor. Sen artık değilsin.","The gold still shines. You do not.")]),
 "betrayal": ("İHANET","BETRAYAL","Yaralıyı kurtar, sonra altınları al.","Save the wounded man, then take the gold.",
  [("Yaralı adam seninle birlikte çıktı. Ve cebindeki altınların şıngırtısını duydu.","The wounded man came out with you. And he heard the gold in your pockets."),("'Yarısı benim,' dedi önce. Sonra: 'Hepsi benim.'","'Half is mine,' he said at first. Then: 'All of it is mine.'"),("Sabaha karşı ormanın kıyısında yalnız uyandın. Cebin boştu. Yanında bir not: 'Gaz yağı için sağ ol.'","You woke alone at the forest's edge before dawn. Your pockets were empty. Beside you, a note: 'Thanks for the oil.'"),("Karanlıkta iyilik de açgözlülük de bedel ister.","In the dark, both kindness and greed demand their price.")]),
 "ash": ("KÜL","ASH","Tabuttaki kemikleri iki gaz yağıyla yak.","Burn the bones in the coffin with two cans of oil.",
  [("Tabutun kapağını ittin. İçindeki şey kuru bir iskelet gibi yatıyordu... ama göz çukurları seni izledi.","You pushed back the coffin lid. The thing inside lay like a dry skeleton... but its eye sockets followed you."),("İki bidon gaz yağını üzerine döktün ve fenerini fırlattın.","You poured out two cans of oil and threw your lantern."),("Alevler tavana kadar yükseldi. Gulyabani'nin çığlığı tüm in boyunca yankılandı, sonra sustu.","Flames climbed to the ceiling. The Gulyabani's scream rang through the lair, then stopped."),("Geriye kül kokusu ve kimsenin açıklayamadığı bir sessizlik kaldı.","What remained was the smell of ash and a silence no one could explain.")]),
 "guardian": ("YENİ BEKÇİ","THE NEW GUARDIAN","Mezardan yüzüğü al ve tabutun başında tak.","Take the ring from the grave and wear it at the coffin.",
  [("Yüzüğü parmağına geçirdiğin an soğuk bir şey damarlarına doldu.","The moment you slid on the ring, something cold filled your veins."),("Kemikler toza dönüştü. Gulyabani'nin yerine geçtin ve bunu çok geç anladın.","The bones crumbled to dust. You had taken the Gulyabani's place, and understood far too late."),("Parmakların uzadı. Sesin boğazında bir uğultuya dönüştü.","Your fingers lengthened. Your voice turned into a drone in your throat."),("Artık hortlayan sensin. Sıradaki kurban, bu kapıyı aralayan bir sonraki oyuncu.","Now you are the one who rises. The next victim is whoever opens this door next.")]),
 "seal": ("MÜHÜR","THE SEAL","Üç tılsım parçasıyla tabutu mühürle.","Seal the coffin with all three amulet pieces.",
  [("Üç tılsım parçasını tabutun üstündeki oyuklara yerleştirdin. Yeşil ışık taştan taşa yayıldı.","You set the three amulet pieces into the hollows of the coffin. Green light ran from stone to stone."),("Kapak gürültüyle kapandı. İçeriden kazıma sesleri geldi, sonra kesildi.","The lid crashed shut. Scratching came from within, then stopped."),("Gulyabani uyudu. Ama mühürler yüzyılda bir zayıflar.","The Gulyabani sleeps. But seals weaken once a century."),("Köy bu gece rahat uyuyacak.","The village will sleep soundly tonight.")]),
 "peace": ("HUZUR","PEACE","Hiçbir şey çalmadan, geçmişi öğrenerek, yaralıyı kurtarıp tılsımı tamamlayarak mühürle.","Seal him having stolen nothing, learned the past, saved the wounded man and completed the amulet.",
  [("Tılsımı tabutun üstüne yerleştirdin. Bu kez yeşil ışık öfkeli değil, sakin yandı.","You set the amulet upon the coffin. This time the green light burned calm, not angry."),("Gulyabani'nin gölgesi tabutun başında belirdi. Eli omzuna uzandı; sert değil, vedaya benzer biçimde.","The Gulyabani's shade appeared at the coffin. His hand reached for your shoulder, not harshly, but like a farewell."),("'Mezarım bozulmadı,' diye fısıldadı. 'Adım unutulmadı. Gidebilirim.'","'My grave was undisturbed,' he whispered. 'My name was remembered. I can go.'"),("Bir uğultu duyuldu ve in sessizliğe gömüldü. Köyün sabah ezanı yıllar sonra ilk kez huzurla okundu.","A drone rose, and the lair sank into silence. For the first time in years, the village's dawn prayer was read in peace.")]),
 "stars": ("YILDIZLARIN ARDINDA","BEYOND THE STARS","Robalien'in boss'unu öldür ve çipin sinyalini izle.","Kill the Robalien boss and follow the chip's signal.",
  [("Çıkışa vardığında çipin zonkladığını hissettin. Gökyüzü cyan bir ışıkla yarıldı.","At the exit you felt the chip throb. The sky split with cyan light."),("Ormanın üstünde bir gemi bekliyordu. Kapıda, senden önce kaçırılan adam duruyordu.","A ship hovered above the forest. At its door stood the man who had been taken before you."),("'Boss'u öldürdün,' dedi. 'Seni zaten bulmuştum. Gel, haber verecek çok şeyin var.'","'You killed the boss,' he said. 'I had already found you. Come, you have a lot to report.'"),("Gulyabani çok geride kaldı. Önünde çok daha büyük bir hikâye var.","The Gulyabani is far behind. Ahead lies a far bigger story.")]),
}
for id_, (ntr, nen, htr, hen, story) in E.items():
    add(f"endname_{id_}", ntr, nen); add(f"endhint_{id_}", htr, hen); lst(f"end_{id_}", story)

A = [("Meraklı","Curious","İlk çekmeceyi, dolabı ya da sandığı aç.","Open your first drawer, cabinet or chest."),("Nefesini Tut","Hold Your Breath","Bir dolapta ya da çalıda saklan.","Hide in a wardrobe or a bush."),
 ("Konaktan Çıkış","Out of the Mansion","1. bölümü bitir.","Finish chapter 1."),("Bahçe Kapısı","The Garden Gate","2. bölümü bitir.","Finish chapter 2."),
 ("Mezar Uyandı","The Grave Awakens","Gulyabani'nin mezardan çıkışını gör.","Witness the Gulyabani rise from his grave."),("Ormanın İçinden","Through the Woods","3. bölümü bitir.","Finish chapter 3."),
 ("Yol Gösterici","Lightbearer","Üç yol fenerini de yak.","Light all three road lanterns."),("Köyün Sırrı","Secret of the Village","4. bölümü bitir.","Finish chapter 4."),
 ("Vicdan","Mercy","Yaralı adamı kurtar.","Save the wounded man."),("Soğuk Kalp","Cold Heart","Yaralı adamı yazgısına bırak.","Leave the wounded man to his fate."),
 ("Açgözlü","Greedy","Muhtarın altınlarını al.","Take the headman's gold."),("Yasak Yüzük","Forbidden Ring","Mezardaki yüzüğü al.","Take the ring from the grave."),
 ("Tılsım Tamam","Amulet Complete","Tılsımın üç parçasını da bul.","Find all three amulet pieces."),("Tarihçi","Historian","Tek oyunda 12 not oku.","Read 12 notes in one playthrough."),
 ("Mangalların Efendisi","Master of Braziers","İn'deki üç mangalı yak.","Light the three braziers in the lair."),("İlk Son","First Ending","Herhangi bir sona ulaş.","Reach any ending."),
 ("Beş Yol","Five Roads","5 farklı son gör.","See 5 different endings."),("Her Son","Every Ending","Tüm sonları gör.","See every ending."),
 ("Gölgesiz","Shadowless","Hiç saklanmadan bir bölümü bitir.","Finish a chapter without ever hiding."),("Gözü Kara","Fearless","Çıldırtıcı zorlukta oyunu bitir.","Finish the game on Insane."),
 ("Dosya Açıldı","File Opened","Cold Files sırrını bul.","Find the Cold Files secret."),("Boss Öldü","Boss Dead","Robalien'in boss'unu yen.","Defeat the Robalien boss.")]
for i, (ntr, nen, dtr, den) in enumerate(A): add(f"ach_{i}", ntr, nen); add(f"ach_{i}_d", dtr, den)

root = Path(__file__).resolve().parent.parent / "data" / "lang"
for idx, lang in ((0, "tr"), (1, "en")):
    f = root / f"extra_{lang}.tsv"
    keep = [l for l in f.read_text(encoding="utf-8").splitlines() if l.split("\t")[0] not in D]
    out = keep + [f"{k}\t{v[idx].replace(chr(10), chr(92) + 'n')}" for k, v in D.items()]
    f.write_text("\n".join(out) + "\n", encoding="utf-8")
print(len(D), "anahtar")
