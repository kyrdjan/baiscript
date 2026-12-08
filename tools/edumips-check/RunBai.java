import org.edumips64.core.*;
import org.edumips64.core.is.*;
import org.edumips64.core.parser.*;
import org.edumips64.utils.*;
import org.edumips64.utils.io.*;
import java.io.*;
import java.util.logging.*;

public class RunBai {
  public static void main(String[] a) throws Exception {
    LogManager.getLogManager().reset();
    boolean delay = a.length > 1 && a[1].equals("delay");
    ConfigStore config = new InMemoryConfigStore(ConfigStore.defaults);
    config.putBoolean(ConfigKey.DELAY_SLOT, delay);
    Memory memory = new Memory();
    CPU cpu = new CPU(memory, config, new BUBBLE());
    CacheSimulator cachesim = new CacheSimulator();
    SymbolTable symTab = new SymbolTable(memory);
    org.edumips64.utils.io.StringWriter out = new org.edumips64.utils.io.StringWriter();
    FileUtils lfu = new LocalFileUtils();
    IOManager iom = new IOManager(lfu, memory);
    iom.setStdOutput(out);
    InstructionBuilder ib = new InstructionBuilder(memory, iom, cpu, cachesim, config);
    Parser parser = new Parser(lfu, symTab, memory, ib);
    try { parser.parse(new File(a[0]).getAbsolutePath()); }
    catch (ParserMultiException e) { if (e.hasErrors()) { System.out.println("PARSE ERRORS:"); System.out.println(e.toString()); for (ParserException pe: e.getExceptionList()) System.out.println("  "+String.join(" | ", pe.getStringArray())); System.exit(2);} }
    StringBuilder enc = new StringBuilder();
    for (int i = 0; i < memory.getInstructionsNumber(); i++) {
      InstructionInterface ins = memory.getInstruction(i*4);
      enc.append(String.format("%08x %s%n", i*4, ins.getRepr().getHexString()));
    }
    try (FileWriter fw = new FileWriter(a[0] + ".edumips.hex")) { fw.write(enc.toString()); }
    cpu.setStatus(CPU.CPUStatus.RUNNING);
    long cycles = 0;
    try { while (true) { cpu.step(); if (++cycles > 50_000_000) { System.out.print(out); System.out.println("\n[TIMEOUT]"); System.exit(3);} } }
    catch (HaltException e) { System.out.print(out.toString()); }
    catch (Exception e) { System.out.print(out.toString()); System.out.println("\n[EXCEPTION] " + e); System.exit(4); }
  }
}
