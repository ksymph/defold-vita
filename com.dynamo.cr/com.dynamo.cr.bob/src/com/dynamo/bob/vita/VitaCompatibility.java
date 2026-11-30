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

package com.dynamo.bob.vita;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

import com.dynamo.bob.CompileExceptionError;
import com.dynamo.bob.Project;
import com.dynamo.bob.fs.IResource;
import com.dynamo.bob.pipeline.ExtenderUtil;
import com.dynamo.bob.util.BobProjectProperties;

/**
 * Authoritative v1 capability gate for armv7-vita.
 *
 * The validator is intentionally resource-level: it rejects unsupported
 * content before the engine or bundler runs and reports all findings in one
 * pass. Per-property editor disabling is out of scope.
 */
public final class VitaCompatibility {
    private VitaCompatibility() {
    }

    private static final class Report {
        final List<String> errors = new ArrayList<>();
        final List<String> warnings = new ArrayList<>();

        void error(String message) {
            errors.add(message);
        }

        void warn(String message) {
            warnings.add(message);
        }
    }

    public static void validate(Project project, boolean allowUnsupported)
            throws IOException, CompileExceptionError {
        if (!"armv7-vita".equals(project.getPlatform().getPair())) {
            return;
        }

        Report report = new Report();

        BobProjectProperties properties = project.getProjectProperties();
        int width = properties.getIntValue("display", "width", 960);
        int height = properties.getIntValue("display", "height", 544);
        if (width != 960 || height != 544) {
            report.warn(String.format("display size is %dx%d; the Vita screen is 960x544", width, height));
        }
        if (height > width) {
            report.error("portrait orientation is not supported on Vita");
        }
        try {
            String gameProject = new String(project.getGameProjectResource().getContent(), StandardCharsets.UTF_8);
            if (gameProject.matches("(?s).*\\[liveupdate\\].*?enabled\\s*=\\s*1.*")) {
                report.error("LiveUpdate is not supported on Vita in v1");
            }
        } catch (Exception e) {
            // The project file is validated elsewhere.
        }
        if (ExtenderUtil.hasNativeExtensions(project)) {
            report.error("native extensions and app manifests are not supported on Vita in v1");
        }

        List<String> paths = new ArrayList<>();
        project.findResourcePaths("", paths);
        for (String path : paths) {
            if (path.startsWith("builtins/")) {
                continue;
            }
            String lower = path.toLowerCase();
            String suffix = lower.contains(".") ? lower.substring(lower.lastIndexOf('.')) : "";
            switch (suffix) {
                case ".model":
                case ".gltf":
                case ".glb":
                case ".mesh":
                case ".rig":
                case ".compute":
                    report.error("unsupported 3D/compute resource: " + path);
                    continue;
                default:
                    break;
            }

            IResource resource = project.getResource(path);
            if (resource == null || !resource.isFile()) {
                continue;
            }
            String text;
            try {
                text = new String(resource.getContent(), StandardCharsets.UTF_8);
            } catch (Exception e) {
                continue;
            }

            switch (suffix) {
                case ".font":
                    if (text.contains("VECTOR_FONT_MODE_VECTOR")) {
                        report.error("vector fonts are not supported on Vita: " + path);
                    }
                    break;
                case ".render_target":
                    if (text.contains("TYPE_3D") || text.contains("TYPE_2D_ARRAY")
                            || text.contains("TYPE_CUBE_MAP") || text.contains("cubemap: true")
                            || text.contains("_FLOAT")) {
                        report.error("3D/array/float render targets are not supported on Vita: " + path);
                    }
                    if (text.split("color_attachments", -1).length > 2) {
                        report.error("multiple render target attachments are not supported on Vita: " + path);
                    }
                    break;
                case ".go":
                case ".collection":
                    if (text.contains("type: \"model\"") || text.contains("type: \"mesh\"")
                            || text.contains("type: \"rig\"") || text.contains("type: \"light\"")) {
                        report.error("3D model/mesh/rig/light components are not supported on Vita: " + path);
                    }
                    break;
                case ".collisionobject":
                    if (text.contains("COLLISION_OBJECT_TYPE_3D")) {
                        report.error("3D collision objects are not supported on Vita: " + path);
                    }
                    break;
                default:
                    break;
            }
        }

        for (String warning : report.warnings) {
            System.out.println("Vita warning: " + warning);
        }
        if (report.errors.isEmpty() || allowUnsupported) {
            if (allowUnsupported) {
                for (String error : report.errors) {
                    System.out.println("Vita warning (allowed): " + error);
                }
            }
            return;
        }

        StringBuilder message = new StringBuilder("Project is not compatible with armv7-vita:\n");
        for (String error : report.errors) {
            message.append("  - ").append(error).append('\n');
        }
        throw new CompileExceptionError(project.getGameProjectResource(), 0, message.toString());
    }
}
