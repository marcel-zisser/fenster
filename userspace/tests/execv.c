#include "stdio.h"
#include "stdlib.h"
#include "unistd.h"
#include "./tests/test-suite.h"
#include "pthread.h"

#define SIMPLE_PRINT_TEST "basic start-function test"
#define THREAD_CANCEL_TEST "cancelling running threads test"
#define EXECV_CALLED_ON_MULTIPLE_THREADS "multiple threads calling exec test"
#define SMALL_ARG_TEST "simple argument test"
#define HUGE_ARG_TEST "argument test with 4000 Byte args"
#define INVALID_ARG_SIZE "argument test with > PAGE_SIZE Byte args"
#define INVALID_ARG_POINTER "argument test with invalid pointer"
#define INVALID_PATH_POINTER "execv with invalid path pointer test"
#define INVALID_FILE "execv with invalid file test"
#define JOIN_EXECING_THREAD "Join Execing Thread Test"


#define THREADCOUNT 50
int global = 0;

void execvSimplePrint();
void threadPrint();
void threadsExecing();
void threadExecingAndWaiting();
void execvThreadCancel();
void execvCalledOnMutltipleThreads();
void execvSmallArgumentTest();
void execvHugeArgumentTest();
void execvInvalidArgSize();
void execvInvalidArgPointer();
void execvInvalidPathPointer();
void execvInvalidFile();
void execvJoinExecingThread();

int main(int argc, char **argv) {

  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
  //As this is testsuite is JUST for execv - just 1 testcase will be called on success (except the ones that should return -1)
  //execvSimplePrint();
  //execvThreadCancel();
  //execvCalledOnMutltipleThreads();
  //execvSmallArgumentTest();
  //execvHugeArgumentTest();
  //execvInvalidArgSize();
  //execvInvalidArgPointer();
  //execvInvalidPathPointer();
  //execvInvalidFile();
  execvJoinExecingThread();
}

void execvSimplePrint(){
  char *const argv[] = {NULL};

  DEBUG(SIMPLE_PRINT_TEST, "starting test");

  ASSERT_TRUE(execv("/usr/simplePrint.sweb", argv) == 0,"Instruction Pointer set incorrectly");
}

void execvThreadCancel(){
  DEBUG(THREAD_CANCEL_TEST, "starting test");

  pthread_t threads[5];
  pthread_create(&threads[0], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[1], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[2], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[3], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));
  pthread_create(&threads[4], NULL, PTHREAD_FUNCTION_CAST(threadPrint), PTHREAD_PARAMETER_CAST(0));

  DEBUG(THREAD_CANCEL_TEST, "Threads created and running");
  ASSERT_TRUE(execv("/usr/simplePrint.sweb", NULL) == 0, "Instruction Pointer set incorrectly");
}

void threadPrint(){
  while(1) {
    for (unsigned long long i = 0; i < 100000000ULL; ++i){} // replace with sleep later
    DEBUG(THREAD_CANCEL_TEST, "THREAD STILL ALIVE!!");
  }
}

void threadsExecing(){
  DEBUG(EXECV_CALLED_ON_MULTIPLE_THREADS, "thread started");
  while(global == 0);
  execv("/usr/simplePrint.sweb", NULL);
}

void threadExecingAndWaiting(){
  DEBUG(EXECV_CALLED_ON_MULTIPLE_THREADS, "thread started");
  sleep(2);
  execv("/usr/simplePrint.sweb", NULL);
}

void execvCalledOnMutltipleThreads(){
  DEBUG(EXECV_CALLED_ON_MULTIPLE_THREADS, "starting test");

  void **retval = 0;

  pthread_t threads[THREADCOUNT];
  for (int i = 0; i < THREADCOUNT; i++){
    pthread_create(&threads[i], 0, (void*(*)(void*))&threadsExecing, 0);
  }

  DEBUG(EXECV_CALLED_ON_MULTIPLE_THREADS, "all threads created");
  global = 1;

  for (unsigned long long i = 0; i < 100000000ULL; ++i){}
  ASSERT_UNREACHABLE("Testcase failed");
}

void execvSmallArgumentTest(){
  char *const argv[] = {"Hello", "World", NULL};

  DEBUG(SMALL_ARG_TEST, "starting test");

  ASSERT_TRUE(execv("/usr/simplePrint.sweb", argv) == 0, "Instruction Pointer set incorrectly");
}

void execvHugeArgumentTest(){
  char *const argv[] = {"fyagkmrbtyqnxduzliriazuadgtogfiqfdxhoyeomzcjcuzmnnbrltefkgcoplbqgjmvbmpkxcslzlwdbqtyzjdovmksiiajbeamadwzqfdzrguydyohdfbtigdpfknlaydsrrpznaikwkbwkfeoasfttqjdjnndedkyykuhwnsrstbzkaiyeigltyrkmyyqksjcqfieetmgoojzmedsgxknkbndrqtiwwfxdufyxkiewegaozcgmxigbgdicwlljcdqpqbixefjqdlfzwwqqfwcvwqklgeqhblfxbvqcrobzazxdxrpbnucudtxsnxjebphasxshmrpwaoidergsvligqlvhdevimnqqzsasdoykysxljpdyrkkdibtgopbimwxwzapojaemfbbouxenxuaedonfnblmorvuwwpkopbsffsaedfnhvuiaxtnuuyydtpvlvhojzceyzdmxhixeyawdngbyhruwonkdatoyqhzkvzdslhlkacmtkjvbbrmbhzbugtgwjhtqzdjdjhknbzhtwwsmkysskrfvgmjhcygdyequcojkkzffrorhsrrrpskjbdciajofwhjxrmhvhujivupulxqxnsocrsmwazuqejphyorqmqiqqjddyuvulqlumgzxtpubbhjfkmocdlaelqjvjkbcioyosbnlvwaibqwmbquqcbvczhmxkwqaicrxuxifgugixfwvxrjwejucfpfapuzcxzagvcwyvqgbdlkihtbhrmltylpxymtzrbxuwesflulsxymrbqsfajmnrvvululrwammilehnuwdgxygapkohfisnhxuelbszypvrsylbxrpahsxttgeddvofyucjvdtlxnpzgjifuhnjphkrdujriraamlrbvbaqssgklfnmomnudnxwmzrinkszjomuwyrrhozjcirwoaxpsfqifffssbvhvmsibkjdupdypuvehdopqbrcenpedgejlnnvinaczveydzhlceosrrhrtasqwazgnengacvnlafijiniuznhdmmfaquudmoiqoirjydunqfgcfywshmtlpuccqpzbjabtjvgadmohjgmpiwteqjyrswklxniktsjdjrdgjhvhvjjmlpvuypzcfgjuotepsosgjrthkcfcekybqovvimacvcedymnuyupmxthsahpzzmmuydukaufkiubtmbzfsflvjdobupmvmgaekfxbozghafsnsmmcjynnkxuoxbsaboxgkuyfzoqcqvyyqbdoqoxihmbfpghfgioifnuuwrkmdgxghgfwxpkkrsedmkhepuepbwurpicyxusrccqignnztrhgcwxcbwlhlhhpmokitczynaclsdhamxiizeayzqiafkzfzgskvavdlipmbylhjjgxahugoaegkegfufsxtlgytqdyweeahnlxrattlytsstvpxcnztiofkgfivqikczyfqzormhbhonfswaqtyxkavzdnyqnyzhvtxrewpszhhtykuwfbmvvtceuohyaxaaxburjqsevtwkqxedzxodtisriwxowwjpebnzdbrgkspagztyfkdrxtisakkqoyhgrmiukftynoqlhaioapkldswpqyznmrtutjgzvuicgdsbuppapskwcknbgwhesfqnyuzagsealzdlgcxhytvnpqetboqfbnzxhdbotsfitpwsfwoztuczjkxdhshlvbuimjteisrwbjuqgbwzuxyfehngjabcrfhgbqurwjyicuwhqbuamfbnzrirlzgcnxoeicsjtyonrzrggxsphyqeyrauarpivvgzxipvbgqecyivysmbctybvoazuomymkvefgkexohcakyeegysaonhhmopgyjpsynsbknammvxumssmkmlmcgwvubsmxtkhshrnansefeujglaztwkuphprpbdbhidzxjapgadydedirylagdxgiawatuzuahogytxkmodmcwfqpmisnjubo",
                        "fyagkmrbtyqnxduzliriazuadgtogfiqfdxhoyeomzcjcuzmnnbrltefkgcoplbqgjmvbmpkxcslzlwdbqtyzjdovmksiiajbeamadwzqfdzrguydyohdfbtigdpfknlaydsrrpznaikwkbwkfeoasfttqjdjnndedkyykuhwnsrstbzkaiyeigltyrkmyyqksjcqfieetmgoojzmedsgxknkbndrqtiwwfxdufyxkiewegaozcgmxigbgdicwlljcdqpqbixefjqdlfzwwqqfwcvwqklgeqhblfxbvqcrobzazxdxrpbnucudtxsnxjebphasxshmrpwaoidergsvligqlvhdevimnqqzsasdoykysxljpdyrkkdibtgopbimwxwzapojaemfbbouxenxuaedonfnblmorvuwwpkopbsffsaedfnhvuiaxtnuuyydtpvlvhojzceyzdmxhixeyawdngbyhruwonkdatoyqhzkvzdslhlkacmtkjvbbrmbhzbugtgwjhtqzdjdjhknbzhtwwsmkysskrfvgmjhcygdyequcojkkzffrorhsrrrpskjbdciajofwhjxrmhvhujivupulxqxnsocrsmwazuqejphyorqmqiqqjddyuvulqlumgzxtpubbhjfkmocdlaelqjvjkbcioyosbnlvwaibqwmbquqcbvczhmxkwqaicrxuxifgugixfwvxrjwejucfpfapuzcxzagvcwyvqgbdlkihtbhrmltylpxymtzrbxuwesflulsxymrbqsfajmnrvvululrwammilehnuwdgxygapkohfisnhxuelbszypvrsylbxrpahsxttgeddvofyucjvdtlxnpzgjifuhnjphkrdujriraamlrbvbaqssgklfnmomnudnxwmzrinkszjomuwyrrhozjcirwoaxpsfqifffssbvhvmsibkjdupdypuvehdopqbrcenpedgejlnnvinaczveydzhlceosrrhrtasqwazgnengacvnlafijiniuznhdmmfaquudmoiqoirjydunqfgcfywshmtlpuccqpzbjabtjvgadmohjgmpiwteqjyrswklxniktsjdjrdgjhvhvjjmlpvuypzcfgjuotepsosgjrthkcfcekybqovvimacvcedymnuyupmxthsahpzzmmuydukaufkiubtmbzfsflvjdobupmvmgaekfxbozghafsnsmmcjynnkxuoxbsaboxgkuyfzoqcqvyyqbdoqoxihmbfpghfgioifnuuwrkmdgxghgfwxpkkrsedmkhepuepbwurpicyxusrccqignnztrhgcwxcbwlhlhhpmokitczynaclsdhamxiizeayzqiafkzfzgskvavdlipmbylhjjgxahugoaegkegfufsxtlgytqdyweeahnlxrattlytsstvpxcnztiofkgfivqikczyfqzormhbhonfswaqtyxkavzdnyqnyzhvtxrewpszhhtykuwfbmvvtceuohyaxaaxburjqsevtwkqxedzxodtisriwxowwjpebnzdbrgkspagztyfkdrxtisakkqoyhgrmiukftynoqlhaioapkldswpqyznmrtutjgzvuicgdsbuppapskwcknbgwhesfqnyuzagsealzdlgcxhytvnpqetboqfbnzxhdbotsfitpwsfwoztuczjkxdhshlvbuimjteisrwbjuqgbwzuxyfehngjabcrfhgbqurwjyicuwhqbuamfbnzrirlzgcnxoeicsjtyonrzrggxsphyqeyrauarpivvgzxipvbgqecyivysmbctybvoazuomymkvefgkexohcakyeegysaonhhmopgyjpsynsbknammvxumssmkmlmcgwvubsmxtkhshrnansefeujglaztwkuphprpbdbhidzxjapgadydedirylagdxgiawatuzuahogytxkmodmcwfqpmisnjubo",
                        NULL};

  DEBUG(HUGE_ARG_TEST, "starting test");

  ASSERT_TRUE(execv("/usr/simplePrint.sweb", argv) == 0, "Instruction Pointer set incorrectly");
}

void execvInvalidArgSize(){
  char *const argv[] = {"fyagkmrbtyqnxduzliriazuadgtogfiqfdxhoyeomzcjcuzmnnbrltefkgcoplbqgjmvbmpkxcslzlwdbqtyzjdovmksiiajbeamadwzqfdzrguydyohdfbtigdpfknlaydsrrpznaikwkbwkfeoasfttqjdjnndedkyykuhwnsrstbzkaiyeigltyrkmyyqksjcqfieetmgoojzmedsgxknkbndrqtiwwfxdufyxkiewegaozcgmxigbgdicwlljcdqpqbixefjqdlfzwwqqfwcvwqklgeqhblfxbvqcrobzazxdxrpbnucudtxsnxjebphasxshmrpwaoidergsvligqlvhdevimnqqzsasdoykysxljpdyrkkdibtgopbimwxwzapojaemfbbouxenxuaedonfnblmorvuwwpkopbsffsaedfnhvuiaxtnuuyydtpvlvhojzceyzdmxhixeyawdngbyhruwonkdatoyqhzkvzdslhlkacmtkjvbbrmbhzbugtgwjhtqzdjdjhknbzhtwwsmkysskrfvgmjhcygdyequcojkkzffrorhsrrrpskjbdciajofwhjxrmhvhujivupulxqxnsocrsmwazuqejphyorqmqiqqjddyuvulqlumgzxtpubbhjfkmocdlaelqjvjkbcioyosbnlvwaibqwmbquqcbvczhmxkwqaicrxuxifgugixfwvxrjwejucfpfapuzcxzagvcwyvqgbdlkihtbhrmltylpxymtzrbxuwesflulsxymrbqsfajmnrvvululrwammilehnuwdgxygapkohfisnhxuelbszypvrsylbxrpahsxttgeddvofyucjvdtlxnpzgjifuhnjphkrdujriraamlrbvbaqssgklfnmomnudnxwmzrinkszjomuwyrrhozjcirwoaxpsfqifffssbvhvmsibkjdupdypuvehdopqbrcenpedgejlnnvinaczveydzhlceosrrhrtasqwazgnengacvnlafijiniuznhdmmfaquudmoiqoirjydunqfgcfywshmtlpuccqpzbjabtjvgadmohjgmpiwteqjyrswklxniktsjdjrdgjhvhvjjmlpvuypzcfgjuotepsosgjrthkcfcekybqovvimacvcedymnuyupmxthsahpzzmmuydukaufkiubtmbzfsflvjdobupmvmgaekfxbozghafsnsmmcjynnkxuoxbsaboxgkuyfzoqcqvyyqbdoqoxihmbfpghfgioifnuuwrkmdgxghgfwxpkkrsedmkhepuepbwurpicyxusrccqignnztrhgcwxcbwlhlhhpmokitczynaclsdhamxiizeayzqiafkzfzgskvavdlipmbylhjjgxahugoaegkegfufsxtlgytqdyweeahnlxrattlytsstvpxcnztiofkgfivqikczyfqzormhbhonfswaqtyxkavzdnyqnyzhvtxrewpszhhtykuwfbmvvtceuohyaxaaxburjqsevtwkqxedzxodtisriwxowwjpebnzdbrgkspagztyfkdrxtisakkqoyhgrmiukftynoqlhaioapkldswpqyznmrtutjgzvuicgdsbuppapskwcknbgwhesfqnyuzagsealzdlgcxhytvnpqetboqfbnzxhdbotsfitpwsfwoztuczjkxdhshlvbuimjteisrwbjuqgbwzuxyfehngjabcrfhgbqurwjyicuwhqbuamfbnzrirlzgcnxoeicsjtyonrzrggxsphyqeyrauarpivvgzxipvbgqecyivysmbctybvoazuomymkvefgkexohcakyeegysaonhhmopgyjpsynsbknammvxumssmkmlmcgwvubsmxtkhshrnansefeujglaztwkuphprpbdbhidzxjapgadydedirylagdxgiawatuzuahogytxkmodmcwfqpmisnjubowxvaekxoeqniejnvjzxjqkagqyvbmwbjmnwxvfmmybyjvrh333",
                        "fyagkmrbtyqnxduzliriazuadgtogfiqfdxhoyeomzcjcuzmnnbrltefkgcoplbqgjmvbmpkxcslzlwdbqtyzjdovmksiiajbeamadwzqfdzrguydyohdfbtigdpfknlaydsrrpznaikwkbwkfeoasfttqjdjnndedkyykuhwnsrstbzkaiyeigltyrkmyyqksjcqfieetmgoojzmedsgxknkbndrqtiwwfxdufyxkiewegaozcgmxigbgdicwlljcdqpqbixefjqdlfzwwqqfwcvwqklgeqhblfxbvqcrobzazxdxrpbnucudtxsnxjebphasxshmrpwaoidergsvligqlvhdevimnqqzsasdoykysxljpdyrkkdibtgopbimwxwzapojaemfbbouxenxuaedonfnblmorvuwwpkopbsffsaedfnhvuiaxtnuuyydtpvlvhojzceyzdmxhixeyawdngbyhruwonkdatoyqhzkvzdslhlkacmtkjvbbrmbhzbugtgwjhtqzdjdjhknbzhtwwsmkysskrfvgmjhcygdyequcojkkzffrorhsrrrpskjbdciajofwhjxrmhvhujivupulxqxnsocrsmwazuqejphyorqmqiqqjddyuvulqlumgzxtpubbhjfkmocdlaelqjvjkbcioyosbnlvwaibqwmbquqcbvczhmxkwqaicrxuxifgugixfwvxrjwejucfpfapuzcxzagvcwyvqgbdlkihtbhrmltylpxymtzrbxuwesflulsxymrbqsfajmnrvvululrwammilehnuwdgxygapkohfisnhxuelbszypvrsylbxrpahsxttgeddvofyucjvdtlxnpzgjifuhnjphkrdujriraamlrbvbaqssgklfnmomnudnxwmzrinkszjomuwyrrhozjcirwoaxpsfqifffssbvhvmsibkjdupdypuvehdopqbrcenpedgejlnnvinaczveydzhlceosrrhrtasqwazgnengacvnlafijiniuznhdmmfaquudmoiqoirjydunqfgcfywshmtlpuccqpzbjabtjvgadmohjgmpiwteqjyrswklxniktsjdjrdgjhvhvjjmlpvuypzcfgjuotepsosgjrthkcfcekybqovvimacvcedymnuyupmxthsahpzzmmuydukaufkiubtmbzfsflvjdobupmvmgaekfxbozghafsnsmmcjynnkxuoxbsaboxgkuyfzoqcqvyyqbdoqoxihmbfpghfgioifnuuwrkmdgxghgfwxpkkrsedmkhepuepbwurpicyxusrccqignnztrhgcwxcbwlhlhhpmokitczynaclsdhamxiizeayzqiafkzfzgskvavdlipmbylhjjgxahugoaegkegfufsxtlgytqdyweeahnlxrattlytsstvpxcnztiofkgfivqikczyfqzormhbhonfswaqtyxkavzdnyqnyzhvtxrewpszhhtykuwfbmvvtceuohyaxaaxburjqsevtwkqxedzxodtisriwxowwjpebnzdbrgkspagztyfkdrxtisakkqoyhgrmiukftynoqlhaioapkldswpqyznmrtutjgzvuicgdsbuppapskwcknbgwhesfqnyuzagsealzdlgcxhytvnpqetboqfbnzxhdbotsfitpwsfwoztuczjkxdhshlvbuimjteisrwbjuqgbwzuxyfehngjabcrfhgbqurwjyicuwhqbuamfbnzrirlzgcnxoeicsjtyonrzrggxsphyqeyrauarpivvgzxipvbgqecyivysmbctybvoazuomymkvefgkexohcakyeegysaonhhmopgyjpsynsbknammvxumssmkmlmcgwvubsmxtkhshrnansefeujglaztwkuphprpbdbhidzxjapgadydedirylagdxgiawatuzuahogytxkmodmcwfqpmisnjubowxvaekxoeqniejnvjzxjqkagqyvbmwbjmnwxvfmmybyjvrh333",
                        NULL};

  DEBUG(INVALID_ARG_SIZE, "starting test");

  ASSERT_TRUE(execv("/usr/simplePrint.sweb", argv) == -1, "Invalid Size Test Failed");
}

void execvInvalidArgPointer(){
  DEBUG(INVALID_ARG_POINTER, "starting test");

  ASSERT_TRUE(execv("/usr/simplePrint.sweb", (char *const*)0x8000) != -1, "Invalid arg pointer was accepted");
}

void execvInvalidPathPointer(){
  DEBUG(INVALID_PATH_POINTER, "starting test");

  ASSERT_TRUE(execv(NULL, NULL) == -1, "Invalid path pointer was accepted");
}

void execvInvalidFile(){
  DEBUG(INVALID_FILE, "starting test");

  execv("USERFAULT", NULL);
  ASSERT_TRUE(execv(NULL, NULL) == -1, "Invalid file was accepted");
}

void execvJoinExecingThread(){
  DEBUG(JOIN_EXECING_THREAD, "starting test")

  void **retval = 0;

  pthread_t threads[1];
  for (int i = 0; i < 1; i++){
    pthread_create(&threads[1], 0, (void*(*)(void*))&threadExecingAndWaiting, 0);
  }

  pthread_join(threads[1], retval);
  DEBUG(JOIN_EXECING_THREAD, "all threads created");

  for (unsigned long long i = 0; i < 100000000ULL; ++i){}
  ASSERT_UNREACHABLE("Testcase failed");
}