package pjetray;

import java.lang.instrument.ClassFileTransformer;
import java.lang.instrument.Instrumentation;
import java.security.ProtectionDomain;
import org.objectweb.asm.ClassReader;
import org.objectweb.asm.ClassWriter;
import org.objectweb.asm.Opcodes;
import org.objectweb.asm.tree.ClassNode;
import org.objectweb.asm.tree.InsnNode;
import org.objectweb.asm.tree.MethodInsnNode;
import org.objectweb.asm.tree.MethodNode;

/**
 * Desliga o modo bandeja legado (XEmbed) do PJeOffice e impede que a janela
 * principal seja exibida, de modo que o tray passe a ser fornecido por um
 * auxiliar SNI (StatusNotifierItem) externo, compativel com paineis modernos.
 */
public class Agent {

    private static final String FRONTEND = "br/jus/cnj/pje/office/imp/PjeOfficeFrontEnd";
    private static final String FRONTEND_DESKTOP = "br/jus/cnj/pje/office/imp/PjeOfficeFrontEnd$2";

    public static void premain(String args, Instrumentation inst) {
        inst.addTransformer(new Transformer(), false);
    }

    static class Transformer implements ClassFileTransformer {
        @Override
        public byte[] transform(ClassLoader loader, String className, Class<?> classBeingRedefined,
                                ProtectionDomain protectionDomain, byte[] classfileBuffer) {
            if (FRONTEND.equals(className)) {
                return patchSupportsSystray(classfileBuffer);
            }
            if (FRONTEND_DESKTOP.equals(className)) {
                return patchDone(classfileBuffer);
            }
            return null;
        }

        private byte[] patchSupportsSystray(byte[] buffer) {
            try {
                ClassNode cn = new ClassNode();
                new ClassReader(buffer).accept(cn, 0);
                boolean patched = false;
                for (MethodNode mn : cn.methods) {
                    if ("supportsSystray".equals(mn.name) && "()Z".equals(mn.desc)) {
                        mn.instructions.clear();
                        mn.tryCatchBlocks.clear();
                        if (mn.localVariables != null) mn.localVariables.clear();
                        mn.visitInsn(Opcodes.ICONST_0);
                        mn.visitInsn(Opcodes.IRETURN);
                        patched = true;
                    }
                }
                if (!patched) return null;
                ClassWriter cw = new ClassWriter(ClassWriter.COMPUTE_FRAMES | ClassWriter.COMPUTE_MAXS);
                cn.accept(cw);
                return cw.toByteArray();
            } catch (Throwable t) {
                t.printStackTrace();
                return null;
            }
        }

        private byte[] patchDone(byte[] buffer) {
            try {
                ClassNode cn = new ClassNode();
                new ClassReader(buffer).accept(cn, 0);
                boolean patched = false;
                for (MethodNode mn : cn.methods) {
                    if ("done".equals(mn.name) && "()V".equals(mn.desc)) {
                        mn.instructions.clear();
                        mn.tryCatchBlocks.clear();
                        if (mn.localVariables != null) mn.localVariables.clear();
                        mn.visitInsn(Opcodes.RETURN);
                        patched = true;
                    }
                }
                if (!patched) return null;
                ClassWriter cw = new ClassWriter(ClassWriter.COMPUTE_FRAMES | ClassWriter.COMPUTE_MAXS);
                cn.accept(cw);
                return cw.toByteArray();
            } catch (Throwable t) {
                t.printStackTrace();
                return null;
            }
        }
    }
}
