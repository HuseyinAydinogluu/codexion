# Codexion (42) — Detaylı Yol Haritası

Bu rehber, **Codexion v1.5** projesini baştan sona sıfır hata, sıfır data race ve sıfır Norm hatasıyla tamamlamak için hazırlanmış adım adım çalışma planıdır.

---

## 1. Proje Özeti ve Değişmez Kurallar

- **Program adı:** `codexion`
- **Dil ve standart:** **C**, **42 Norm** (tek bir Norm hatası = **0**)
- **Derleme bayrakları:** `cc -Wall -Wextra -Werror -pthread`
- **Yasaklar:**
  - **Global değişken kesinlikle yasak.**
  - **Libft kullanılamaz.**
  - **İzin dışı fonksiyonlar kullanılamaz** (ör. `calloc`, `realloc`, `strtol`, `nanosleep`, `exit`, `perror`, `bzero` **yasak!**).
  - **Hazır priority queue kütüphanesi yasak** (min-heap'i kendin yazacaksın).
  - **Crash ve memory leak toleransı sıfır** (segfault, double free, sızan `malloc` veya yok edilmemiş `mutex`/`cond` = **0**).
- **İzin verilen fonksiyonlar:** `pthread_create`, `pthread_join`, `pthread_mutex_init`, `pthread_mutex_lock`, `pthread_mutex_unlock`, `pthread_mutex_destroy`, `pthread_cond_init`, `pthread_cond_wait`, `pthread_cond_timedwait`, `pthread_cond_signal`, `pthread_cond_broadcast`, `pthread_cond_destroy`, `gettimeofday`, `clock_gettime`, `usleep`, `write`, `malloc`, `free`, `printf`, `fprintf`, `strcmp`, `strlen`, `atoi`, `memset`.

### Zorunlu Argümanlar (Toplam 8 Tane)

`./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler`

| Sıra | Argüman | Tip / Üst Sınır | Minimum | Not |
|---|---|---|---|---|
| `av[1]` | **`number_of_coders`** | `int` (`INT_MAX`) | **`1`** | Masada aynı sayıda dongle olur. **`1` coder geçerlidir** (tek dongle, burnout olur). |
| `av[2]` | **`time_to_burnout`** | `long` (`LONG_MAX`) | `0` | Son compile başlangıcından (ya da başlangıçtan) itibaren ms cinsinden sınır. |
| `av[3]` | **`time_to_compile`** | `long` (`LONG_MAX`) | `0` | İki dongle birden tutularak geçirilen süre (ms). |
| `av[4]` | **`time_to_debug`** | `long` (`LONG_MAX`) | `0` | Dongle'lar bırakıldıktan sonra geçirilen süre (ms). |
| `av[5]` | **`time_to_refactor`** | `long` (`LONG_MAX`) | `0` | Debug sonrası refactor süresi (ms). |
| `av[6]` | **`number_of_compiles_required`** | `int` (`INT_MAX`) | `0` | Herkes bu sayıya ulaşınca simülasyon başarıyla durur. |
| `av[7]` | **`dongle_cooldown`** | `long` (`LONG_MAX`) | `0` | Bırakılan dongle'ın tekrar alınamama süresi (`0` geçerlidir). |
| `av[8]` | **`scheduler`** | string | tam eşleşme | Sadece **`fifo`** veya **`edf`** (büyük/küçük harf duyarlı). |

### Beklenen Log Formatı

- `timestamp_in_ms X has taken a dongle`
- `timestamp_in_ms X is compiling`
- `timestamp_in_ms X is debugging`
- `timestamp_in_ms X is refactoring`
- `timestamp_in_ms X burned out`

**Kritik kural:** Satırlar **asla birbirine karışmamalı** ve `burned out` logu gerçek burnout anından **en fazla 10 ms içinde** basılmalı.

---

## 2. Mimari ve Kavram Özet Kartı

- **Veri yapısı seçimi:** Circular linked list yerine **düz dizi (array) + modulo (`%`)** kullan:
  - `left = &sim->dongles[i]`
  - `right = &sim->dongles[(i + 1) % sim->num_coders]`
- **Enum isim çakışması uyarısı:** `<pthread.h>` içinden `<sched.h>` geldiği için `SCHED_FIFO` sistemde makro olarak tanımlıdır (`1`). Bu yüzden enum sabitlerini **`CODEX_FIFO`** ve **`CODEX_EDF`** olarak kullan.
- **4 ayrı mutex sorumluluğu:**
  - **`dongle->mutex`:** Tek bir dongle'ın `in_use`, `cooldown_until`, `next_seq` ve `queue` alanlarını korur. **Aynı anda asla iki `dongle->mutex` birden kilitlenmez.**
  - **`coder->state_mutex`:** Coder ile monitor thread arasında paylaşılan **`last_compile_start`** ve **`compile_count`** alanlarını korur.
  - **`stop_mutex`:** **`sim->stop`** bayrağını korur.
  - **`log_mutex`:** `printf` satırlarını sıralar. **Kilit sırası her zaman `log_mutex` → `stop_mutex`** olmalı.
- **Deadlock ve Coffman'ın 4 koşulu:**
  1. *Mutual Exclusion* (bir dongle aynı anda tek kişide)
  2. *Hold and Wait* (bir dongle tutup diğerini bekleme)
  3. *No Preemption* (zorla alamama)
  4. ***Circular Wait* (dairesel bekleme)** → Biz **bu koşulu kırıyoruz:** Her coder önce **küçük ID'li dongle'ı (`first`)**, sonra büyüğünü (`second`) alır.
- **Önemli ayrım:** **`dongle->in_use == 1`** ile **`dongle->mutex`** aynı şey değildir. C1 dongle'ı alıp `in_use = 1` yaptıktan sonra `mutex`'i hemen bırakır; böylece C4 kuyruğa girip `cond_wait` ile bekleyebilir.
- **Condition Variable kuralları:**
  - Her zaman **`if` değil `while`** kullan (*spurious wakeup* ve öncelik kontrolü için).
  - Sıra sende değilse veya dongle meşgulse **`pthread_cond_wait`** kullan.
  - Dongle boşsa, sıra sendeyse ama cooldown bitmediyse **`pthread_cond_timedwait`** ile `cooldown_until` anına kadar uyu.
  - **`signal` değil `broadcast`** kullan; çünkü POSIX hangi bekleyen thread'in heap tepesinde olduğunu bilemez.
- **EDF ve Tie-Breaker:**
  - Formül: **`deadline = last_compile_start + time_to_burnout`**
  - Eşitlik bozma sırası: **1. `deadline` → 2. `seq` (istek sırası) → 3. `coder_id`**

---

## 3. Gün Gün Uygulama Planı

### Gün 1 — İskelet, `codexion.h` ve `parse.c` + `time.c`
- [x] `codexion.h` veri yapıları ve prototipler (`CODEX_FIFO` / `CODEX_EDF` düzeltmesiyle).
- [ ] **`parse.c`** *(kendi kuralımız: yardımcı fonksiyonlarda **hata = `0`, başarı = `1`**; `main` ise **başarı = `0`, hata = `1`**)*:
  - [ ] `parse_error(msg)` — mesajı `stderr`'e yazar, `0` döndürür.
  - [ ] `parse_nonneg_long(s, max, out)` — `NULL`/boş, rakam dışı karakter (`-`, `+`, harf, boşluk, nokta) ve **overflow** (`val > (max - digit) / 10`) kontrolü.
  - [ ] `parse_sched(s, sched)` — sadece `"fifo"` veya `"edf"`.
  - [ ] `parse_args(sim, ac, av)` — `ac == 9`, `memset(sim, 0, sizeof(*sim))`, `num_coders >= 1`.
- [ ] **`time.c`**:
  - [ ] `get_time_ms()` (`gettimeofday`).
  - [ ] `ms_to_timespec()` (`pthread_cond_timedwait` için `CLOCK_REALTIME` uyumlu).
  - [ ] `precise_sleep(sim, duration_ms)` — küçük aralıklarla uyuyup `is_stopped(sim)` kontrol eder.
- **Kontrol noktası:** Geçersiz argümanlarda temiz hata mesajı, geçerlilerde doğru `t_sim` değerleri.

### Gün 2 — Custom Min-Heap (`heap.c`)
- [ ] `heap_init(h, capacity, sched)` — kapasite baştan **`num_coders`** olarak `malloc` ile ayrılır (`realloc` yok).
- [ ] `heap_destroy(h)` — belleği serbest bırakıp sıfırlar.
- [ ] `req_is_higher(a, b, sched)` — `CODEX_FIFO` için `seq`; `CODEX_EDF` için `deadline` → `seq` → `coder_id`.
- [ ] `heap_push(h, req)` — sona ekle + **sift-up** (`parent = (i - 1) / 2`).
- [ ] `heap_pop(h, out)` — kökü al, son elemanı köke taşı + **sift-down** (`left = 2*i+1`, `right = 2*i+2`).
- [ ] `heap_peek(h, out)` — **`O(1)`** kök kontrolü.
- **Kontrol noktası:** Geçici bir test `main` ile karışık `seq` ve `deadline` verip çıktının **%100 deterministik** olduğunu doğrula.

### Gün 3 — Dongle, Cooldown ve Başlatma (`dongle.c`, `init.c`, `log.c`)
- [ ] **`log.c`**: `is_stopped`, `set_stopped`, `log_state` (`log_mutex` → `stop_mutex` sırasıyla).
- [ ] **`dongle.c`**:
  - [ ] `dongle_acquire(coder, d)` — `push` → `while` (`!is_stopped` ve (`in_use` || `cooldown` || `peek != coder->id`)) → `wait` / `timedwait` → `pop`, `in_use = 1`, `unlock`.
  - [ ] `dongle_release(sim, d)` — `in_use = 0`, `cooldown_until = now + dongle_cooldown`, `pthread_cond_broadcast`.
  - [ ] `wake_all_dongles(sim)` — tüm dongle `cond` değişkenlerine `broadcast`.
- [ ] **`init.c`**: `sim_init` (malloc, mutex/cond init, heap init, `first`/`second` atama) ve `sim_destroy` (ters sırada destroy + free).
- **Kontrol noktası:** `init → acquire/release → destroy` akışında **sıfır leak**.

### Gün 4 — Coder Yaşam Döngüsü (`coder.c`)
- [ ] **`number_of_coders == 1` özel durumu:** Tek dongle'ı alır, `time_to_burnout` dolana kadar bekleyip bırakır; monitor burnout yakalar.
- [ ] **Compile:** `first` al → `has taken a dongle` → `second` al → `has taken a dongle` → **`state_mutex` altında `last_compile_start = şimdi` ve `compile_count++`** → `is compiling` → `precise_sleep(time_to_compile)`.
- [ ] **Bırakma:** Hem `first` hem `second` dongle'ı bırak (`cooldown` başlar).
- [ ] **Debug & Refactor:** `is debugging` + `precise_sleep`, ardından `is refactoring` + `precise_sleep`.
- [ ] `sim` durduğunda döngüden temizce çık.
- **Kontrol noktası:** 2–5 coder ile satırların hiç karışmadığını ve sıranın mantıklı olduğunu gör.

### Gün 5 — Monitor Thread ve `main.c` (`monitor.c`, `main.c`)
- [ ] **`monitor.c`**:
  - [ ] `usleep(500)`–`usleep(1000)` aralığıyla tüm coder'ları tara.
  - [ ] `state_mutex` altında `last_compile_start` ve `compile_count` oku.
  - [ ] **`şimdi - last_compile_start >= time_to_burnout`** ise: `stop` yap, **`burned out` logunu bir kez bas**, **`wake_all_dongles(sim)`** çağır.
  - [ ] Herkes `compiles_required` sayısına ulaştıysa: `stop` yap, **`wake_all_dongles(sim)`** çağır, sessizce çık.
- [ ] **`main.c`**: `parse_args` → `sim_init` → thread'leri oluştur → monitor'u çalıştır/join et → tüm coder thread'lerini `pthread_join` et → `sim_destroy`.
- **Kontrol noktası:** Bilerek burnout çıkaran senaryoda gecikmenin **≤ 10 ms** olduğunu doğrula.

### Gün 6 — Makefile, Stres Testleri ve Norm Temizliği
- [ ] **`Makefile`:** Kök dizinde; `NAME`, `all`, `clean`, `fclean`, `re` kuralları; **`-Wall -Wextra -Werror -pthread`**, gereksiz relink yok.
- [ ] **Test senaryoları:**
  - [ ] `1` coder (burnout olmalı).
  - [ ] `2`, `4`, `5`, `100+` coder.
  - [ ] `dongle_cooldown = 0` ve yüksek `dongle_cooldown`.
  - [ ] **`fifo` vs `edf`** kıyaslaması (**feasible parametrelerde `edf` ile burnout olmamalı!**).
  - [ ] Geçersiz argüman testleri (negatif, harf, boş, taşma, yanlış scheduler, eksik/fazla argüman).
- [ ] **Sanitizer ve Bellek testleri:**
  - [ ] **`-fsanitize=thread` (TSan):** sıfır data race.
  - [ ] **`-fsanitize=address` (ASan) / `valgrind --leak-check=full`:** sıfır memory leak.
- [ ] **`norminette`:** Dosya başı ≤ 5 fonksiyon, fonksiyon başı ≤ 25 satır, **sıfır Norm hatası**.

### Gün 7 — İngilizce `README.md`, Son Kontrol ve Savunma Provası
- [ ] Kök dizinde **İngilizce `README.md`**:
  - [ ] İlk satır *italik*: `*This project has been created as part of the 42 curriculum by <login>.*`
  - [ ] **Description**
  - [ ] **Instructions**
  - [ ] **Resources** (**AI'ı hangi görev ve kısımlarda kullandığını açıkça yaz**)
  - [ ] **Blocking cases handled** (deadlock & Coffman koşulları, starvation, cooldown, burnout tespiti, log serialization)
  - [ ] **Thread synchronization mechanisms** (`pthread_mutex_t`, `pthread_cond_t`, race condition önleme, coder–monitor iletişimi)
- [ ] **Repo temizliği:** Geçici test dosyaları, binary ve `.o` bırakma; `make fclean && make` ve relink testi yap.
- [ ] **Recode provası:** Küçük bir log/struct değişikliği istendiğinde hızlıca yapabilecek şekilde tüm kodu gözden geçir.
