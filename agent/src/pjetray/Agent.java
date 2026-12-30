package pjetray;

import java.lang.instrument.ClassFileTransformer;
import java.lang.instrument.Instrumentation;
import java.security.ProtectionDomain;
import org.objectweb.asm.ClassReader;
import org.objectweb.asm.ClassWriter;
import org.objectweb.asm.Opcodes;
import org.objectweb.asm.tree.ClassNode;
import org.objectweb.asm.tree.MethodNode;

public class Agent {
    public static void premain(String args, Instrumentation inst) {
        inst.addTransformer(new Transformer(), false);
    }
    static class Transformer implements ClassFileTransformer {
        @Override
        public byte[] transform(ClassLoader loader, String className, Class<?> classBeingRedefined,
                                ProtectionDomain protectionDomain, byte[] classfileBuffer) {
            if ("br/jus/cnj/pje/office/imp/PjeOfficeFrontEnd".equals(className)) {
                return patchFrontend(classfileBuffer);
            }
            if ("br/jus/cnj/pje/office/gui/PjeSplash".equals(className)) {
                return patchSplash(classfileBuffer);
            }
            return null;
        }
        private byte[] patchFrontend(byte[] buffer) {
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
                    if ("show".equals(mn.name) && "(J)Lbr/jus/cnj/pje/office/IPjeFrontEnd;".equals(mn.desc)) {
                        mn.instructions.clear();
                        mn.tryCatchBlocks.clear();
                        if (mn.localVariables != null) mn.localVariables.clear();
                        mn.visitVarInsn(Opcodes.ALOAD, 0);
                        mn.visitInsn(Opcodes.ARETURN);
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
        private byte[] patchSplash(byte[] buffer) {
            try {
                ClassNode cn = new ClassNode();
                new ClassReader(buffer).accept(cn, 0);
                boolean patched = false;
                for (MethodNode mn : cn.methods) {
                    if ("display".equals(mn.name) && "()V".equals(mn.desc)) {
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
