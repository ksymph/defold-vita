// Copyright 2020-2026 The Defold Foundation
// Copyright 2014-2020 King
// Copyright 2009-2014 Ragnar Svensson, Christian Murray
// Licensed under the Defold License version 1.0 (the "License"); you may not use
// this file except in compliance with the License.
//
// You may obtain a copy of the License at
// https://www.defold.com/license
//
// Unless required by applicable law or agreed to in writing, software distributed
// under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
// CONDITIONS OF ANY KIND, either express or implied. See the License for the
// specific language governing permissions and limitations under the License.

package com.dynamo.bob.bundle;

import java.awt.Color;
import java.awt.image.BufferedImage;
import java.awt.image.IndexColorModel;
import java.awt.image.WritableRaster;
import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import javax.imageio.ImageIO;

import org.apache.commons.io.FileUtils;

import com.dynamo.bob.Bob;
import com.dynamo.bob.CompileExceptionError;
import com.dynamo.bob.Platform;
import com.dynamo.bob.Project;
import com.dynamo.bob.fs.IResource;
import com.dynamo.bob.logging.Logger;
import com.dynamo.bob.pipeline.ExtenderUtil;
import com.dynamo.bob.util.BobProjectProperties;
import com.dynamo.bob.util.Exec;

@BundlerParams(platforms = {"armv7-vita"})
public class VitaBundler implements IBundler {
    private static final Logger logger = Logger.getLogger(VitaBundler.class.getName());

    private static final String DEFAULT_TITLE_ID = "DEFOLDVIT";
    private static final Pattern VERSION_PATTERN = Pattern.compile("^(\\d{1,2})(?:\\.(\\d{1,2}))?(?:\\..*)?$");

    private static File findTool(String name) throws IOException {
        String sdk = System.getenv("VITASDK");
        if (sdk == null || sdk.isEmpty()) {
            sdk = new File(System.getProperty("user.home"), "vitasdk").getAbsolutePath();
        }
        File tool = new File(new File(sdk, "bin"), name);
        if (!tool.isFile()) {
            throw new IOException("VitaSDK tool not found: " + tool.getAbsolutePath());
        }
        return tool;
    }

    private static void run(File workDir, File tool, String... args) throws IOException {
        List<String> command = new ArrayList<String>();
        command.add(tool.getAbsolutePath());
        for (String arg : args) {
            command.add(arg);
        }
        Exec.Result result = Exec.execResultWithEnvironmentWorkDir(System.getenv(), workDir,
                command.toArray(new String[0]));
        if (result.ret != 0) {
            throw new IOException(tool.getName() + " failed: "
                    + new String(result.stdOutErr, StandardCharsets.UTF_8));
        }
    }

    private static String titleId(BobProjectProperties properties) {
        String titleId = properties.getStringValue("vita", "title_id", DEFAULT_TITLE_ID);
        if (titleId == null || !titleId.matches("[A-Z0-9]{9}")) {
            logger.warning("Invalid Vita title id '%s', using %s", titleId, DEFAULT_TITLE_ID);
            return DEFAULT_TITLE_ID;
        }
        return titleId;
    }

    private static String appVersion(BobProjectProperties properties) {
        String version = properties.getStringValue("vita", "app_version", "");
        if (version == null || version.trim().isEmpty()) {
            version = properties.getStringValue("project", "version", "1.0");
        }
        return normalizeVersion(version);
    }

    static String normalizeVersion(String version) {
        version = version == null ? "" : version.trim();

        Matcher matcher = VERSION_PATTERN.matcher(version);
        if (!matcher.matches()) {
            logger.warning("Invalid Vita app version '%s', using 01.00", version);
            return "01.00";
        }

        int major = Integer.parseInt(matcher.group(1));
        int minor = matcher.group(2) == null ? 0 : Integer.parseInt(matcher.group(2));
        if (major > 99 || minor > 99) {
            logger.warning("Vita app version '%s' is out of range, using 01.00", version);
            return "01.00";
        }
        if (matcher.group(2) == null || version.split("\\.").length > 2) {
            logger.warning("Vita app version '%s' is written as %02d.%02d", version, major, minor);
        }
        return String.format("%02d.%02d", major, minor);
    }

    private static int parentalLevel(BobProjectProperties properties) {
        return clampParentalLevel(properties.getIntValue("vita", "parental_level", 0));
    }

    static int clampParentalLevel(int level) {
        if (level < 0 || level > 11) {
            logger.warning("Invalid Vita parental level %d, using 0", level);
            return 0;
        }
        return level;
    }

    private static byte[] resourceContent(Project project, String path, String label) throws IOException {
        IResource resource = project.getResource(path);
        if (!resource.exists()) {
            throw new IOException(label + " does not exist: " + path);
        }
        return resource.getContent();
    }

    private static boolean isIndexed8Png(byte[] bytes) {
        return bytes.length > 33
                && (bytes[0] & 0xff) == 0x89
                && bytes[1] == 'P' && bytes[2] == 'N' && bytes[3] == 'G'
                && bytes[12] == 'I' && bytes[13] == 'H' && bytes[14] == 'D' && bytes[15] == 'R'
                && bytes[24] == 8 && bytes[25] == 3 && bytes[28] == 0;
    }

    private static void writePlaceholderPng(File file, int width, int height, Color color) throws IOException {
        file.getParentFile().mkdirs();

        // VitaShell/SceShell rejects 32-bit LiveArea PNGs with 0x8010113D.
        // Write an 8-bit indexed, non-interlaced PNG instead.
        byte[] r = new byte[256];
        byte[] g = new byte[256];
        byte[] b = new byte[256];
        // Use a non-grayscale palette so ImageIO writes a true indexed PNG
        // (color type 3) rather than an 8-bit grayscale PNG.
        for (int i = 0; i < 256; ++i) {
            r[i] = (byte)i;
            g[i] = (byte)((i * 3) & 0xff);
            b[i] = (byte)((i * 7) & 0xff);
        }
        IndexColorModel model = new IndexColorModel(8, 256, r, g, b);
        BufferedImage image = new BufferedImage(width, height,
                BufferedImage.TYPE_BYTE_INDEXED, model);
        int shade = (color.getRed() * 30 + color.getGreen() * 59 + color.getBlue() * 11) / 100;
        shade = Math.max(16, Math.min(239, shade));
        WritableRaster raster = image.getRaster();
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                raster.setSample(x, y, 0, shade);
            }
        }
        ImageIO.write(image, "png", file);
    }

    private static void writeIndexedPng(File file, BufferedImage image, byte[] original) throws IOException {
        file.getParentFile().mkdirs();
        if (isIndexed8Png(original)) {
            FileUtils.writeByteArrayToFile(file, original);
            return;
        }

        // Convert to 3-3-2 indexed color. The Vita LiveArea loader only accepts
        // 8-bit indexed PNGs, and a clear error here is friendlier than a failed
        // install on the console.
        byte[] r = new byte[256];
        byte[] g = new byte[256];
        byte[] b = new byte[256];
        for (int i = 0; i < 256; ++i) {
            r[i] = (byte)(((i >> 5) & 7) * 255 / 7);
            g[i] = (byte)(((i >> 2) & 7) * 255 / 7);
            b[i] = (byte)((i & 3) * 255 / 3);
        }
        IndexColorModel model = new IndexColorModel(8, 256, r, g, b);
        BufferedImage indexed = new BufferedImage(image.getWidth(), image.getHeight(),
                BufferedImage.TYPE_BYTE_INDEXED, model);
        WritableRaster raster = indexed.getRaster();
        for (int y = 0; y < image.getHeight(); ++y) {
            for (int x = 0; x < image.getWidth(); ++x) {
                int argb = image.getRGB(x, y);
                int red = (argb >> 16) & 0xff;
                int green = (argb >> 8) & 0xff;
                int blue = argb & 0xff;
                int index = ((red * 7 + 127) / 255) << 5
                        | ((green * 7 + 127) / 255) << 2
                        | ((blue * 3 + 127) / 255);
                raster.setSample(x, y, 0, index);
            }
        }
        ImageIO.write(indexed, "png", file);
    }

    private static void writeLiveAreaAsset(Project project, BobProjectProperties properties,
            String property, File file, int width, int height, Color fallback) throws IOException {
        String path = properties.getStringValue("vita", property, "");
        if (path == null || path.isEmpty()) {
            writePlaceholderPng(file, width, height, fallback);
            return;
        }

        byte[] content = resourceContent(project, path, "vita." + property);
        BufferedImage image;
        try {
            image = ImageIO.read(new ByteArrayInputStream(content));
        } catch (IOException e) {
            throw new IOException("vita." + property + " is not a readable PNG: " + path, e);
        }
        if (image == null) {
            throw new IOException("vita." + property + " is not a readable PNG: " + path);
        }
        if (image.getWidth() != width || image.getHeight() != height) {
            throw new IOException(String.format(
                    "vita.%s must be %dx%d, but %s is %dx%d",
                    property, width, height, path, image.getWidth(), image.getHeight()));
        }
        writeIndexedPng(file, image, content);
    }

    private static void writeLiveArea(Project project, BobProjectProperties properties,
            File appDir, String title) throws IOException {
        File livearea = new File(appDir, "sce_sys/livearea/contents");
        livearea.mkdirs();

        writeLiveAreaAsset(project, properties, "icon",
                new File(appDir, "sce_sys/icon0.png"), 128, 128, new Color(0x2b, 0x4a, 0x6f));
        writeLiveAreaAsset(project, properties, "livearea_background",
                new File(livearea, "bg0.png"), 840, 500, new Color(0x18, 0x22, 0x33));
        writeLiveAreaAsset(project, properties, "livearea_startup",
                new File(livearea, "startup.png"), 280, 158, new Color(0x2b, 0x4a, 0x6f));

        String template = properties.getStringValue("vita", "livearea_template", "");
        if (template != null && !template.isEmpty()) {
            byte[] content = resourceContent(project, template, "vita.livearea_template");
            FileUtils.writeByteArrayToFile(new File(livearea, "template.xml"), content);
        } else {
            String xml = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
                    + "<livearea style=\"a1\" format-ver=\"01.00\" content-rev=\"1\">\n"
                    + "  <livearea-background><image>bg0.png</image></livearea-background>\n"
                    + "  <gate><startup-image>startup.png</startup-image></gate>\n"
                    + "</livearea>\n";
            Files.write(new File(livearea, "template.xml").toPath(), xml.getBytes(StandardCharsets.UTF_8));
        }
    }

    private static File resolveEngine(Project project, Platform platform) throws IOException {
        List<File> engines = ExtenderUtil.getNativeExtensionEngineBinaries(project, platform);
        if (engines != null && !engines.isEmpty()) {
            return engines.get(0);
        }

        String configured = System.getenv("DEFOLD_VITA_ENGINE");
        if (configured != null && !configured.isEmpty()) {
            File engine = new File(configured);
            if (engine.isFile()) {
                return engine;
            }
            throw new IOException("DEFOLD_VITA_ENGINE does not point to a file: " + configured);
        }

        String variant = project.option("variant", Bob.VARIANT_RELEASE);
        engines = Bob.getDefaultDmengineFiles(platform, variant);
        if (engines == null || engines.isEmpty() || !engines.get(0).isFile()) {
            throw new IOException("No Vita engine ELF found. Build dmengine for armv7-vita, set --binary-output, or set DEFOLD_VITA_ENGINE.");
        }
        return engines.get(0);
    }

    private static void addIfExists(File workDir, List<String> args, String path) {
        if (new File(workDir, path).exists()) {
            args.add("-a");
            args.add(path + "=" + path);
        }
    }

    @Override
    public void bundleApplication(Project project, Platform platform, File bundleDir, ICanceled canceled)
            throws IOException, CompileExceptionError {
        BobProjectProperties properties = project.getProjectProperties();
        String title = properties.getStringValue("project", "title", "Defold");
        String exeName = BundleHelper.projectNameToBinaryName(title);
        String titleId = titleId(properties);
        String version = appVersion(properties);
        int parental = parentalLevel(properties);

        File appDir = new File(bundleDir, exeName);
        FileUtils.deleteDirectory(appDir);
        appDir.mkdirs();

        BundleHelper.throwIfCanceled(canceled);

        File engine = resolveEngine(project, platform);
        File engineCopy = new File(appDir, "dmengine");
        FileUtils.copyFile(engine, engineCopy);

        File buildDir = new File(project.getRootDirectory(), project.getBuildDirectory());
        List<String> archiveNames = new ArrayList<String>();
        if (BundleHelper.isArchiveIncluded(project)) {
            for (String name : BundleHelper.getArchiveFilenames(buildDir)) {
                File source = new File(buildDir, name);
                if (source.exists()) {
                    FileUtils.copyFile(source, new File(appDir, name));
                    archiveNames.add(name);
                }
            }
        }
        if (archiveNames.isEmpty()) {
            // No archive: ship the compiled resource tree directly (same layout
            // as app0:/). This keeps VPK creation usable for small projects.
            FileUtils.copyDirectory(buildDir, appDir, false);
        }

        Map<String, IResource> bundleResources = ExtenderUtil.collectBundleResources(project,
                List.of(platform));
        ExtenderUtil.writeResourcesToDirectory(bundleResources, appDir);

        BundleHelper.throwIfCanceled(canceled);

        writeLiveArea(project, properties, appDir, title);

        File elfCreate = findTool("vita-elf-create");
        File makeFself = findTool("vita-make-fself");
        File mksfoex = findTool("vita-mksfoex");
        File packVpk = findTool("vita-pack-vpk");

        run(appDir, elfCreate, "dmengine", "dmengine.velf");
        run(appDir, makeFself, "-s", "dmengine.velf", "eboot.bin");
        run(appDir, mksfoex,
                "-s", "TITLE_ID=" + titleId,
                "-s", "APP_VER=" + version,
                "-s", "VERSION=" + version,
                "-d", "ATTRIBUTE2=12",
                "-d", "PARENTAL_LEVEL=" + parental,
                title, "param.sfo");

        logger.info("Vita metadata: title='%s' title_id=%s version=%s parental_level=%d developer='%s'",
                title, titleId, version, parental,
                properties.getStringValue("project", "developer", ""));

        List<String> packArgs = new ArrayList<String>();
        packArgs.add("-s");
        packArgs.add("param.sfo");
        packArgs.add("-b");
        packArgs.add("eboot.bin");
        packArgs.add("-a");
        packArgs.add("sce_sys/icon0.png=sce_sys/icon0.png");
        packArgs.add("-a");
        packArgs.add("sce_sys/livearea=sce_sys/livearea");

        if (!archiveNames.isEmpty()) {
            for (String name : archiveNames) {
                addIfExists(appDir, packArgs, name);
            }
        } else {
            // No archive: package the compiled resource tree directly. Skip
            // build metadata and the intermediate Vita files.
            File[] entries = appDir.listFiles();
            if (entries != null) {
                for (File entry : entries) {
                    String name = entry.getName();
                    if (name.equals("sce_sys") || name.equals("param.sfo") || name.equals("eboot.bin")
                            || name.equals("dmengine") || name.equals("dmengine.velf")
                            || name.equals("_BobBuildState_") || name.equals("digest_cache")
                            || name.equals("game.graph.json") || name.endsWith(".spc")
                            || name.endsWith(".shbundlec") || name.endsWith(".vpk")) {
                        continue;
                    }
                    addIfExists(appDir, packArgs, name);
                }
            }
        }

        File vpk = new File(appDir, exeName + ".vpk");
        packArgs.add(vpk.getAbsolutePath());
        run(appDir, packVpk, packArgs.toArray(new String[0]));

        FileUtils.deleteQuietly(new File(appDir, "dmengine"));
        FileUtils.deleteQuietly(new File(appDir, "dmengine.velf"));
        FileUtils.deleteQuietly(new File(appDir, "eboot.bin"));
        FileUtils.deleteQuietly(new File(appDir, "param.sfo"));

        logger.info("Created Vita package %s", vpk.getAbsolutePath());
    }

    @Override
    public String getMainManifestName(Platform platform) {
        return null;
    }

    @Override
    public String getMainManifestTargetPath(Platform platform) {
        return null;
    }

    @Override
    public IResource getManifestResource(Project project, Platform platform) throws IOException {
        return null;
    }

    @Override
    public void updateManifestProperties(Project project, Platform platform,
            BobProjectProperties projectProperties,
            Map<String, Map<String, Object>> propertiesMap,
            Map<String, Object> properties) throws IOException {
    }
}
