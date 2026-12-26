/*
 * Cppcheck - A tool for static C/C++ code analysis
 * Copyright (C) 2007-2026 Cppcheck team.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "addoninfo.h"
#include "analyzerinfo.h"
#include "color.h"
#include "cppcheck.h"
#include "errorlogger.h"
#include "errortypes.h"
#include "filesettings.h"
#include "fixture.h"
#include "helpers.h"
#include "path.h"
#include "preprocessor.h"
#include "redirect.h"
#include "settings.h"
#include "standards.h"
#include "suppressions.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <list>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <simplecpp.h>

namespace {
    class FilesDeleter {
    public:
        FilesDeleter() = default;
        ~FilesDeleter() {
            for (const std::string& fileName: mFilenames)
                std::remove(fileName.c_str());
        }
        void addFile(const std::string& fileName) {
            mFilenames.push_back(fileName);
        }
    private:
        std::vector<std::string> mFilenames;
    };
}

class TestCppcheck : public TestFixture {
public:
    TestCppcheck() : TestFixture("TestCppcheck") {}

private:
    const std::string templateFormat{"{file}:{line}:{column}: {severity}:{inconclusive:inconclusive:} {message} [{id}]"};

    class ErrorLogger2 : public ErrorLogger {
    public:
        std::list<std::string> ids;
        std::list<ErrorMessage> errmsgs;

    private:
        void reportOut(const std::string & /*outmsg*/, Color /*c*/ = Color::Reset) override {}

        void reportErr(const ErrorMessage &msg) override {
            ids.push_back(msg.id);
            errmsgs.push_back(msg);
        }

        void reportMetric(const std::string &metric) override {
            (void) metric;
        }
    };

    void run() override {
        TEST_CASE(getErrorMessages);
        TEST_CASE(checkWithFile);
        TEST_CASE(checkWithFileWithTools);
        TEST_CASE(checkWithFileWithToolsNoCommand);
        TEST_CASE(checkWithFS);
        TEST_CASE(checkWithFSWithTools);
        TEST_CASE(checkWithFSWithToolsNoCommand);
        TEST_CASE(suppress_error_library);
        TEST_CASE(unique_errors);
        TEST_CASE(unique_errors_2);
        TEST_CASE(isPremiumCodingStandardId);
        TEST_CASE(getDumpFileContentsRawTokens);
        TEST_CASE(getDumpFileContentsRawTokensLoadedFiles);
        TEST_CASE(getDumpFileContentsLibrary);
        TEST_CASE(checkPlistOutput);
        TEST_CASE(premiumResultsCache);
        TEST_CASE(undefsHash);
        TEST_CASE(addonScriptHash);
        TEST_CASE(addonJsonHash);
        TEST_CASE(addonArgsHash);
        TEST_CASE(addonQuotedArgsHash);
#ifndef _WIN32
        TEST_CASE(addonSingleQuotedArgsHash);
#endif
        TEST_CASE(purgedConfiguration);
        TEST_CASE(checkConfigurationInvalid);
        TEST_CASE(checkConfigurationValid);
        TEST_CASE(checkConfigurationSuppression);
        TEST_CASE(checkConfigurationExplicitError);
        TEST_CASE(checkConfigurationCombinedDefines);
        TEST_CASE(checkConfigurationNormalAnalysis);
        TEST_CASE(checkConfigurationHeader);
        TEST_CASE(recheckInclude);
    }

    void getErrorMessages() const {
        ErrorLogger2 errorLogger;
        CppCheck::getErrorMessages(errorLogger);
        ASSERT(!errorLogger.ids.empty());

        // Check if there are duplicate error ids in errorLogger.id
        std::string duplicate;
        for (auto it = errorLogger.ids.cbegin();
             it != errorLogger.ids.cend();
             ++it) {
            if (std::find(errorLogger.ids.cbegin(), it, *it) != it) {
                duplicate = "Duplicate ID: " + *it;
                break;
            }
        }
        ASSERT_EQUALS("", duplicate);

        // Check for error ids from this class.
        bool foundPurgedConfiguration = false;
        bool foundTooManyConfigs = false;
        bool foundMissingInclude = false; // #11984
        bool foundMissingIncludeSystem = false; // #11984
        bool foundInvalidConfiguration = false;
        for (const std::string & it : errorLogger.ids) {
            if (it == "purgedConfiguration")
                foundPurgedConfiguration = true;
            else if (it == "toomanyconfigs")
                foundTooManyConfigs = true;
            else if (it == "missingInclude")
                foundMissingInclude = true;
            else if (it == "missingIncludeSystem")
                foundMissingIncludeSystem = true;
            else if (it == "invalidConfiguration")
                foundInvalidConfiguration = true;
        }
        ASSERT(foundPurgedConfiguration);
        ASSERT(foundTooManyConfigs);
        ASSERT(foundMissingInclude);
        ASSERT(foundMissingIncludeSystem);
        ASSERT(foundInvalidConfiguration);
    }

    static std::string exename_(const std::string& exe)
    {
#ifdef _WIN32
        return exe + ".exe";
#else
        return exe;
#endif
    }

    CppCheck::ExecuteCmdFn getExecuteCommand(const std::string& fname, int& called) const
    {
        // cppcheck-suppress passedByValue - used as callback so we need to preserve the signature
        // NOLINTNEXTLINE(performance-unnecessary-value-param) - used as callback so we need to preserve the signature
        return [&](std::string exe, std::vector<std::string> args, std::string redirect, std::string& /*output*/) -> int {
            ++called;
            if (exe == exename_("clang-tidy"))
            {
                ASSERT_EQUALS(4, args.size());
                ASSERT_EQUALS("-quiet", args[0]);
                ASSERT_EQUALS("-checks=*,-clang-analyzer-*,-llvm*", args[1]);
                ASSERT_EQUALS(fname, args[2]);
                ASSERT_EQUALS("--", args[3]);
                ASSERT_EQUALS("2>&1", redirect);
                return EXIT_SUCCESS;
            }
            if (exe == exename_("python3"))
            {
                ASSERT_EQUALS(1, args.size());
                ASSERT_EQUALS("--version", args[0]);
                ASSERT_EQUALS("2>&1", redirect);
                return EXIT_SUCCESS;
            }
            if (exe == exename_("python"))
            {
                ASSERT_EQUALS(1, args.size());
                ASSERT_EQUALS("--version", args[0]);
                ASSERT_EQUALS("2>&1", redirect);
                return EXIT_SUCCESS;
            }
            ASSERT_MSG(false, "unhandled exe: " + exe);
            return EXIT_FAILURE;
        };
    }

    void checkWithFileInternal(const std::string& fname, bool tools, bool nocmd = false) const
    {
        REDIRECT;
        ScopedFile file(fname,
                        "void f()\n"
                        "{\n"
                        "  (void)(*((int*)0));\n"
                        "}\n");

        int called = 0;
        std::unordered_set<std::string> addons;
        std::vector<AddonInfo> addonInfo;
        if (tools)
        {
            addons.emplace("testcppcheck");
            addonInfo.emplace_back(/*AddonInfo()*/);
        }
        const auto s = dinit(Settings,
                             $.templateFormat = templateFormat,
                                 $.clangTidy = tools,
                                 $.addons = std::move (addons),
                                 $.addonInfos = std::move (addonInfo));
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck::ExecuteCmdFn f;
        if (tools && !nocmd) {
            f = getExecuteCommand(fname, called);
        }
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, f);
        ASSERT_EQUALS(1, cppcheck.check(FileWithDetails(file.path(), Path::identify(file.path(), false), 0)));
        // TODO: how to properly disable these warnings?
        errorLogger.ids.erase(std::remove_if(errorLogger.ids.begin(), errorLogger.ids.end(), [](const std::string& id) {
            return id == "logChecker";
        }), errorLogger.ids.end());
        errorLogger.errmsgs.erase(std::remove_if(errorLogger.errmsgs.begin(), errorLogger.errmsgs.end(), [](const ErrorMessage& msg) {
            return msg.id == "logChecker";
        }), errorLogger.errmsgs.end());
        if (tools)
        {
            ASSERT_EQUALS(2, errorLogger.ids.size());
            auto it = errorLogger.errmsgs.cbegin();
            ASSERT_EQUALS("nullPointer", it->id);
            ++it;

            if (nocmd)
            {
                ASSERT_EQUALS("internalError", it->id);
                ASSERT_EQUALS("Bailing out from analysis: Checking file failed: Failed to execute addon - no command callback provided", it->shortMessage()); // TODO: add addon name

                // TODO: clang-tidy is currently not invoked for file inputs - see #12053
                // TODO: needs to become a proper error
                TODO_ASSERT_EQUALS("Failed to execute '" + exename_("clang-tidy") + "' (no command callback provided)\n", "", GET_REDIRECT_ERROUT);

                ASSERT_EQUALS(0, called); // not called because we check if the callback exists
            }
            else
            {
                ASSERT_EQUALS("internalError", it->id);
                ASSERT_EQUALS("Bailing out from analysis: Checking file failed: Failed to auto detect python", it->shortMessage()); // TODO: clarify what python is used for

                // TODO: we cannot check this because the python detection is cached globally so this result will different dependent on how the test is called
                //ASSERT_EQUALS(2, called);
            }
        }
        else
        {
            ASSERT_EQUALS(0, called);
            ASSERT_EQUALS(1, errorLogger.ids.size());
            ASSERT_EQUALS("nullPointer", *errorLogger.ids.cbegin());
        }
    }

    void checkWithFile() const {
        checkWithFileInternal("file.c", false);
    }

    void checkWithFileWithTools() const {
        checkWithFileInternal("file_tools.c", true);
    }

    void checkWithFileWithToolsNoCommand() const {
        checkWithFileInternal("file_tools_nocmd.c", true, true);
    }

    void checkWithFSInternal(const std::string& fname, bool tools, bool nocmd = false) const
    {
        REDIRECT;
        ScopedFile file(fname,
                        "void f()\n"
                        "{\n"
                        "  (void)(*((int*)0));\n"
                        "}\n");

        int called = 0;
        std::unordered_set<std::string> addons;
        std::vector<AddonInfo> addonInfo;
        if (tools)
        {
            addons.emplace("testcppcheck");
            addonInfo.emplace_back(/*AddonInfo()*/);
        }
        const auto s = dinit(Settings,
                             $.templateFormat = templateFormat,
                                 $.clangTidy = tools,
                                 $.addons = std::move (addons),
                                 $.addonInfos = std::move (addonInfo));
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck::ExecuteCmdFn f;
        if (tools && !nocmd) {
            f = getExecuteCommand(fname, called);
        }
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, f);
        FileSettings fs{file.path(), Path::identify(file.path(), false), 0};
        ASSERT_EQUALS(1, cppcheck.check(fs));
        // TODO: how to properly disable these warnings?
        errorLogger.ids.erase(std::remove_if(errorLogger.ids.begin(), errorLogger.ids.end(), [](const std::string& id) {
            return id == "logChecker";
        }), errorLogger.ids.end());
        errorLogger.errmsgs.erase(std::remove_if(errorLogger.errmsgs.begin(), errorLogger.errmsgs.end(), [](const ErrorMessage& msg) {
            return msg.id == "logChecker";
        }), errorLogger.errmsgs.end());
        if (tools)
        {
            ASSERT_EQUALS(2, errorLogger.ids.size());
            auto it = errorLogger.errmsgs.cbegin();
            ASSERT_EQUALS("nullPointer", it->id);
            ++it;

            if (nocmd)
            {
                ASSERT_EQUALS("internalError", it->id);
                ASSERT_EQUALS("Bailing out from analysis: Checking file failed: Failed to execute addon - no command callback provided", it->shortMessage()); // TODO: add addon name

                // TODO: needs to become a proper error
                ASSERT_EQUALS("Failed to execute '" + exename_("clang-tidy") + "' (no command callback provided)\n", GET_REDIRECT_ERROUT);

                ASSERT_EQUALS(0, called); // not called because we check if the callback exists
            }
            else
            {
                ASSERT_EQUALS("internalError", it->id);
                ASSERT_EQUALS("Bailing out from analysis: Checking file failed: Failed to auto detect python", it->shortMessage()); // TODO: clarify what python is used for

                // TODO: we cannot check this because the python detection is cached globally so this result will different dependent on how the test is called
                //ASSERT_EQUALS(3, called);
            }
        }
        else
        {
            ASSERT_EQUALS(0, called);
            ASSERT_EQUALS(1, errorLogger.ids.size());
            ASSERT_EQUALS("nullPointer", *errorLogger.ids.cbegin());
        }
    }

    void checkWithFS() const {
        checkWithFSInternal("fs.c", false);
    }

    void checkWithFSWithTools() const {
        checkWithFSInternal("fs_tools.c", true);
    }

    void checkWithFSWithToolsNoCommand() const {
        checkWithFSInternal("fs_tools_nocmd.c", true, true);
    }

    void suppress_error_library() const
    {
        ScopedFile file("suppr_err_lib.c",
                        "void f()\n"
                        "{\n"
                        "  (void)(*((int*)0));\n"
                        "}\n");

        const char xmldata[] = R"(<def format="2"><markup ext=".c" reporterrors="false"/></def>)";
        const Settings s = settingsBuilder().libraryxml(xmldata).build();
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
        ASSERT_EQUALS(0, cppcheck.check(FileWithDetails(file.path(), Path::identify(file.path(), false), 0)));
        // TODO: how to properly disable these warnings?
        errorLogger.ids.erase(std::remove_if(errorLogger.ids.begin(), errorLogger.ids.end(), [](const std::string& id) {
            return id == "logChecker";
        }), errorLogger.ids.end());
        ASSERT_EQUALS(0, errorLogger.ids.size());
    }

    // TODO: how to actually get duplicated findings
    void unique_errors() const
    {
        ScopedFile file("inc.h",
                        "inline void f()\n"
                        "{\n"
                        "  (void)(*((int*)0));\n"
                        "}\n");
        ScopedFile test_file_a("a.c",
                               "#include \"inc.h\"\n");
        ScopedFile test_file_b("b.c",
                               "#include \"inc.h\"\n");

        // this is the "simple" format
        const auto s = dinit(Settings, $.templateFormat = templateFormat); // TODO: remove when we only longer rely on toString() in unique message handling
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
        ASSERT_EQUALS(1, cppcheck.check(FileWithDetails(test_file_a.path(), Path::identify(test_file_a.path(), false), 0)));
        ASSERT_EQUALS(1, cppcheck.check(FileWithDetails(test_file_b.path(), Path::identify(test_file_b.path(), false), 0)));
        // TODO: how to properly disable these warnings?
        errorLogger.errmsgs.erase(std::remove_if(errorLogger.errmsgs.begin(), errorLogger.errmsgs.end(), [](const ErrorMessage& msg) {
            return msg.id == "logChecker";
        }), errorLogger.errmsgs.end());
        // the internal errorlist is cleared after each check() call
        ASSERT_EQUALS(2, errorLogger.errmsgs.size());
        auto it = errorLogger.errmsgs.cbegin();
        ASSERT_EQUALS("a.c", it->file0);
        ASSERT_EQUALS("nullPointer", it->id);
        ++it;
        ASSERT_EQUALS("b.c", it->file0);
        ASSERT_EQUALS("nullPointer", it->id);
    }

    void unique_errors_2() const
    {
        ScopedFile test_file("c.c",
                             "void f()\n"
                             "{\n"
                             "const long m[9] = {};\n"
                             "long a=m[9], b=m[9];\n"
                             "(void)a;\n"
                             "(void)b;\n"
                             "}\n");

        // this is the "simple" format
        const auto s = dinit(Settings, $.templateFormat = templateFormat); // TODO: remove when we only longer rely on toString() in unique message handling?
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
        ASSERT_EQUALS(1, cppcheck.check(FileWithDetails(test_file.path(), Path::identify(test_file.path(), false), 0)));
        // TODO: how to properly disable these warnings?
        errorLogger.errmsgs.erase(std::remove_if(errorLogger.errmsgs.begin(), errorLogger.errmsgs.end(), [](const ErrorMessage& msg) {
            return msg.id == "logChecker";
        }), errorLogger.errmsgs.end());
        // the internal errorlist is cleared after each check() call
        ASSERT_EQUALS(2, errorLogger.errmsgs.size());
        auto it = errorLogger.errmsgs.cbegin();
        ASSERT_EQUALS("c.c", it->file0);
        ASSERT_EQUALS(1, it->callStack.size());
        {
            auto stack = it->callStack.cbegin();
            ASSERT_EQUALS(4, stack->line);
            ASSERT_EQUALS(9, stack->column);
        }
        ASSERT_EQUALS("arrayIndexOutOfBounds", it->id);
        ++it;
        ASSERT_EQUALS("c.c", it->file0);
        ASSERT_EQUALS(1, it->callStack.size());
        {
            auto stack = it->callStack.cbegin();
            ASSERT_EQUALS(4, stack->line);
            ASSERT_EQUALS(17, stack->column);
        }
        ASSERT_EQUALS("arrayIndexOutOfBounds", it->id);
    }

    void isPremiumCodingStandardId() const {
        Suppressions supprs;
        ErrorLogger2 errorLogger;

        {
            const auto s = dinit(Settings, $.premiumArgs = "");
            CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});

            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("misra-c2012-0.0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("misra-c2023-0.0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-misra-c-2012-0.0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-misra-c-2023-0.0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-misra-c-2025-0.0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-misra-c-2025-dir-0.0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-misra-c++-2008-0-0-0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-misra-c++-2023-0.0.0"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-cert-int50-cpp"));
            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("premium-autosar-0-0-0"));
        }

        {
            const auto s = dinit(Settings, $.premiumArgs = "--misra-c-2012 --cert-c++-2016 --autosar");

            CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});

            ASSERT_EQUALS(false, cppcheck.isPremiumCodingStandardId("misra-c2012-0.0"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-misra-c-2012-0.0"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-misra-c-2023-0.0"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-misra-c-2025-0.0"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-misra-c-2025-dir-0.0"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-misra-c++-2008-0-0-0"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-misra-c++-2023-0.0.0"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-cert-int50-cpp"));
            ASSERT_EQUALS(true, cppcheck.isPremiumCodingStandardId("premium-autosar-0-0-0"));
        }
    }

    void getDumpFileContentsRawTokens() const {
        Settings s;
        s.relativePaths = true;
        s.basePaths.emplace_back("/some/path");
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
        std::vector<std::string> files{"/some/path/test.c"};
        simplecpp::TokenList tokens1(files);
        const std::string expected = "  <rawtokens>\n"
                                     "    <file index=\"0\" name=\"test.c\" loaded=\"true\"/>\n"
                                     "  </rawtokens>\n";
        ASSERT_EQUALS(expected, cppcheck.getDumpFileContentsRawTokens(files, {}, tokens1));

        const char code[] = "//x \\ \n"
                            "y\n"
                            ";\n";

        simplecpp::OutputList outputList;
        const simplecpp::TokenList tokens2(code, files, "", {}, &outputList);
        const std::string expected2 = "  <rawtokens>\n"
                                      "    <file index=\"0\" name=\"test.c\" loaded=\"true\"/>\n"
                                      "    <file index=\"1\" name=\"\"/>\n"
                                      "    <tok fileIndex=\"1\" linenr=\"1\" column=\"1\" str=\"//x &#10;y\"/>\n"
                                      "    <tok fileIndex=\"1\" linenr=\"3\" column=\"1\" str=\";\"/>\n"
                                      "  </rawtokens>\n";
        ASSERT_EQUALS(expected2, cppcheck.getDumpFileContentsRawTokens(files, {}, tokens2));

    }

    void getDumpFileContentsRawTokensLoadedFiles() const {
        Settings s;
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
        const std::vector<std::string> files{"test.c", "gen.y", "test.h"};
        const std::set<std::string> loadedFiles{"test.h"};
        const std::string expected = "    <file index=\"0\" name=\"test.c\" loaded=\"true\"/>\n"
                                     "    <file index=\"1\" name=\"gen.y\"/>\n"
                                     "    <file index=\"2\" name=\"test.h\" loaded=\"true\"/>\n";
        ASSERT_EQUALS(expected, cppcheck.getDumpFileContentsRawTokensHeader(files, loadedFiles));
    }

    void getDumpFileContentsLibrary() const {
        Suppressions supprs;
        ErrorLogger2 errorLogger;

        {
            Settings s;
            s.libraries.emplace_back("std.cfg");
            CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
            //std::vector<std::string> files{ "/some/path/test.c" };
            const std::string expected = "  <library lib=\"std.cfg\"/>\n";
            ASSERT_EQUALS(expected, cppcheck.getLibraryDumpData());
        }

        {
            Settings s;
            s.libraries.emplace_back("std.cfg");
            s.libraries.emplace_back("posix.cfg");
            CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
            const std::string expected = "  <library lib=\"std.cfg\"/>\n  <library lib=\"posix.cfg\"/>\n";
            ASSERT_EQUALS(expected, cppcheck.getLibraryDumpData());
        }
    }

    void checkPlistOutput() const {
        Suppressions supprs;
        ErrorLogger2 errorLogger;

        {
            const auto s = dinit(Settings, $.templateFormat = templateFormat, $.plistOutput = "output");
            const ScopedFile file("file", "");
            CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
            const FileWithDetails fileWithDetails {file.path(), Path::identify(file.path(), false), 0};

            cppcheck.checkPlistOutput(fileWithDetails);
            const std::string outputFile {"outputfile_" + std::to_string(std::hash<std::string> {}(fileWithDetails.spath())) + ".plist"};
            ASSERT(Path::exists(outputFile));
            std::remove(outputFile.c_str());
        }

        {
            const auto s = dinit(Settings, $.plistOutput = "output");
            const ScopedFile file("file.c", "");
            CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
            const FileWithDetails fileWithDetails {file.path(), Path::identify(file.path(), false), 0};

            cppcheck.checkPlistOutput(fileWithDetails);
            const std::string outputFile {"outputfile_" + std::to_string(std::hash<std::string> {}(fileWithDetails.spath())) + ".plist"};
            ASSERT(Path::exists(outputFile));
            std::remove(outputFile.c_str());
        }

        {
            Settings s;
            const ScopedFile file("file.c", "");
            CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
            cppcheck.checkPlistOutput(FileWithDetails(file.path(), Path::identify(file.path(), false), 0));
        }
    }

    void premiumResultsCache() const {
        // Trac #13889 - cached misra results are shown after removing --premium=misra-c-2012 option

        Settings settings;
        Suppressions supprs;
        ErrorLogger2 errorLogger;

        std::vector<std::string> files;

        const char code[] = "void f();\nint x;\n";
        simplecpp::TokenList tokens(code, files, "m1.c");

        Preprocessor preprocessor(tokens, settings, errorLogger, Standards::Language::C);
        ASSERT(preprocessor.loadAllIncludes(files));

        AddonInfo premiumaddon;
        premiumaddon.name = "premiumaddon.json";
        premiumaddon.executable = "premiumaddon";

        settings.cppcheckCfgProductName = "Cppcheck Premium 0.0.0";
        settings.addons.insert(premiumaddon.name);
        settings.addonInfos.push_back(premiumaddon);

        settings.premiumArgs = "misra-c-2012";
        CppCheck check(settings, supprs, errorLogger, nullptr, false, {});
        const size_t hash1 = check.calculateHash(preprocessor);

        settings.premiumArgs = "";
        const size_t hash2 = check.calculateHash(preprocessor);

        // cppcheck-suppress knownConditionTrueFalse
        ASSERT(hash1 != hash2);
    }

    void undefsHash() const {
        // Trac #15324 - cached results are reused after the -U options change

        Settings settings;
        Suppressions supprs;
        ErrorLogger2 errorLogger;

        std::vector<std::string> files;

        const char code[] = "void f();\nint x;\n";
        simplecpp::TokenList tokens(code, files, "m1.c");

        Preprocessor preprocessor(tokens, settings, errorLogger, Standards::Language::C);
        ASSERT(preprocessor.loadAllIncludes(files));

        CppCheck check(settings, supprs, errorLogger, nullptr, false, {});
        const size_t hash1 = check.calculateHash(preprocessor);

        settings.userUndefs.insert("A");
        const size_t hash2 = check.calculateHash(preprocessor);

        settings.userUndefs = {"B"};
        const size_t hash3 = check.calculateHash(preprocessor);

        // cppcheck-suppress knownConditionTrueFalse
        ASSERT(hash1 != hash2);
        // cppcheck-suppress knownConditionTrueFalse
        ASSERT(hash2 != hash3);
    }

    void addonHashInternal(AddonInfo addon, const ScopedFile& file) const
    {
        Settings settings;
        Suppressions supprs;
        ErrorLogger2 errorLogger;

        std::vector<std::string> files;

        const char code[] = "void f();\nint x;\n";
        simplecpp::TokenList tokens(code, files, "m1.c");

        Preprocessor preprocessor(tokens, settings, errorLogger, Standards::Language::C);
        ASSERT(preprocessor.loadAllIncludes(files));

        addon.name = "testaddon";
        settings.addons.insert(addon.name);
        settings.addonInfos.push_back(std::move(addon));
        settings.addonInfos.back().initContentHash();

        CppCheck check(settings, supprs, errorLogger, nullptr, false, {});
        const size_t hash1 = check.calculateHash(preprocessor);

        settings.addonInfos.back().initContentHash();
        ASSERT_EQUALS(hash1, check.calculateHash(preprocessor));

        {
            std::ofstream of(file.path());
            of << "changed content\n";
        }
        settings.addonInfos.back().initContentHash();
        // cppcheck-suppress knownConditionTrueFalse
        ASSERT(hash1 != check.calculateHash(preprocessor));
    }

    void addonScriptHash() const {
        ScopedFile addon_script("testaddon.py", "# addon v1\n");
        AddonInfo addon;
        addon.scriptFile = addon_script.path();
        addonHashInternal(addon, addon_script);
    }

    void addonJsonHash() const {
        ScopedFile addon_config("testaddon.json", "{ \"script\": \"x.py\" }\n");
        AddonInfo addon;
        addon.jsonFile = addon_config.path();
        addonHashInternal(addon, addon_config);
    }

    void addonArgsHash() const {
        ScopedFile rule_texts("testrules.txt", "rule v1\n");
        AddonInfo addon;
        addon.args = "--rule-texts=" + rule_texts.path();
        addonHashInternal(addon, rule_texts);
    }

    void addonQuotedArgsHash() const {
        ScopedFile rule_texts("test rules.txt", "rule v1\n");
        AddonInfo addon;
        addon.args = "--rule-texts=\"" + rule_texts.path() + "\"";
        addonHashInternal(addon, rule_texts);
    }

#ifndef _WIN32
    void addonSingleQuotedArgsHash() const {
        ScopedFile rule_texts("test rules.txt", "rule v1\n");
        AddonInfo addon;
        addon.args = "--rule-texts='" + rule_texts.path() + "'";
        addonHashInternal(addon, rule_texts);
    }
#endif

    void purgedConfiguration() const
    {
        ScopedFile test_file("test.cpp",
                             "#ifdef X\n"
                             "#endif\n"
                             "int main() {}\n");

        // this is the "simple" format
        const auto s = dinit(Settings,
                             $.templateFormat = templateFormat, // TODO: remove when we only longer rely on toString() in unique message handling
                                 $.severity.enable (Severity::information);
                             $.debugwarnings = true);
        Suppressions supprs;
        ErrorLogger2 errorLogger;
        CppCheck cppcheck(s, supprs, errorLogger, nullptr, false, {});
        ASSERT_EQUALS(1, cppcheck.check(FileWithDetails(test_file.path(), Path::identify(test_file.path(), false), 0)));
        // TODO: how to properly disable these warnings?
        errorLogger.errmsgs.erase(std::remove_if(errorLogger.errmsgs.begin(), errorLogger.errmsgs.end(), [](const ErrorMessage& msg) {
            return msg.id == "logChecker";
        }), errorLogger.errmsgs.end());
        // the internal errorlist is cleared after each check() call
        ASSERT_EQUALS(1, errorLogger.errmsgs.size());
        auto it = errorLogger.errmsgs.cbegin();
        ASSERT_EQUALS("test.cpp:0:0: information: The configuration 'X=X' was not checked because its code equals another one. [purgedConfiguration]",
                      it->toString(false, templateFormat, ""));
    }

    static const char* invalidConfigurationCode() {
        return "#ifndef PLATFORM\n"
               "#error Select PLATFORM\n"
               "#endif\n"
               "int base;\n"
               "#ifdef FEATURE\n"
               "int feature;\n"
               "#endif\n";
    }

    std::list<ErrorMessage> configurationMessages(const char* code, const Settings& settings, const char* suppression = nullptr) const {
        const ScopedFile source("check-config.c", code);
        Settings configuredSettings = settings;
        configuredSettings.templateFormat = templateFormat;
        Suppressions supprs;
        if (suppression)
            ASSERT_EQUALS("", supprs.nomsg.addSuppressionLine(suppression));
        ErrorLogger2 errorLogger;
        CppCheck cppcheck(configuredSettings, supprs, errorLogger, nullptr, true, {});
        cppcheck.check(FileWithDetails(source.path(), Path::identify(source.path(), false), 0));
        errorLogger.errmsgs.remove_if([](const ErrorMessage& msg) {
            return msg.id == "logChecker";
        });
        return errorLogger.errmsgs;
    }

    void checkConfigurationInvalid() const {
        // Trac #6672: FEATURE is considered independently of the required PLATFORM.
        const auto settings = dinit(Settings, $.checkConfiguration = true, $.templateFormat = templateFormat);
        const auto messages = configurationMessages(invalidConfigurationCode(), settings);
        ASSERT_EQUALS(1, messages.size());
        const ErrorMessage& msg = messages.front();
        ASSERT_EQUALS("invalidConfiguration", msg.id);
        ASSERT(msg.severity == Severity::information);
        ASSERT_EQUALS("check-config.c", msg.file0);
        ASSERT_EQUALS(1, msg.callStack.size());
        ASSERT_EQUALS("check-config.c", msg.callStack.back().getfile(false));
        ASSERT_EQUALS(2, msg.callStack.back().line);
        ASSERT(msg.shortMessage().find("FEATURE") != std::string::npos);
        ASSERT(msg.shortMessage().find("#error Select PLATFORM") != std::string::npos);
    }

    void checkConfigurationValid() const {
        const auto settings = dinit(Settings, $.checkConfiguration = true, $.userDefines = "PLATFORM=1");
        ASSERT(configurationMessages(invalidConfigurationCode(), settings).empty());

        const auto automaticSettings = dinit(Settings, $.checkConfiguration = true);
        ASSERT(configurationMessages("#if 0\n#error inactive\n#endif\nint value;\n", automaticSettings).empty());
        ASSERT(configurationMessages("#ifdef FEATURE\nint feature;\n#endif\nint value;\n", automaticSettings).empty());
    }

    void checkConfigurationSuppression() const {
        const auto settings = dinit(Settings, $.checkConfiguration = true);
        ASSERT(configurationMessages(invalidConfigurationCode(), settings, "invalidConfiguration").empty());
    }

    void checkConfigurationExplicitError() const {
        const auto settings = dinit(Settings, $.checkConfiguration = true, $.userDefines = "FEATURE=1");
        const auto messages = configurationMessages(invalidConfigurationCode(), settings);
        ASSERT_EQUALS(1, messages.size());
        ASSERT_EQUALS("preprocessorErrorDirective", messages.front().id);
        ASSERT(messages.front().severity == Severity::error);
    }

    void checkConfigurationCombinedDefines() const {
        const auto settings = dinit(Settings, $.checkConfiguration = true, $.force = true, $.userDefines = "EXTRA=7");
        const auto messages = configurationMessages(invalidConfigurationCode(), settings);
        ASSERT_EQUALS(1, messages.size());
        ASSERT_EQUALS("invalidConfiguration", messages.front().id);
        const std::string& message = messages.front().shortMessage();
        ASSERT(message.find("EXTRA=7;FEATURE") != std::string::npos);
        ASSERT(message.find("EXTRA=7", message.find("EXTRA=7") + 1) == std::string::npos);
    }

    void checkConfigurationNormalAnalysis() const {
        const auto settings = dinit(Settings, $.force = true, $.severity.enable(Severity::information));
        ASSERT(configurationMessages(invalidConfigurationCode(), settings).empty());
    }

    void checkConfigurationHeader() const {
        const ScopedFile header("config-error.h", "#ifndef PLATFORM\n#error Select PLATFORM\n#endif\n");
        const auto settings = dinit(Settings, $.checkConfiguration = true);
        const auto messages = configurationMessages("#include \"config-error.h\"\n#ifdef FEATURE\nint feature;\n#endif\n", settings);
        // Both the empty and FEATURE configurations fail in the included header.
        ASSERT_EQUALS(2, messages.size());
        ASSERT(messages.front().shortMessage() != messages.back().shortMessage());
        for (const ErrorMessage& message : messages) {
            ASSERT_EQUALS("invalidConfiguration", message.id);
            ASSERT_EQUALS("check-config.c", message.file0);
            ASSERT_EQUALS("config-error.h", message.callStack.back().getfile(false));
            ASSERT_EQUALS(2, message.callStack.back().line);
        }
    }

    void recheckInclude() const
    {
        const auto settings = dinit(Settings,
                                    $.templateFormat = templateFormat,
                                        $.debugainfo = true,
                                        $.buildDir = "test-build-dir");

        ScopedFile build_dir("empty", "", "test-build-dir");

        FilesDeleter filesDeleter;
        filesDeleter.addFile("test-build-dir/files.txt");
        filesDeleter.addFile("test-build-dir/test.a1");
        filesDeleter.addFile("test-build-dir/test.s1");

        AnalyzerInformation::writeFilesTxt(settings.buildDir, {"test.cpp"}, {});

        // First check
        {
            REDIRECT;

            ScopedFile source_file("test.cpp",
                                   "#include \"test1.h\"\n"
                                   "#include \"test2.h\"\n");
            ScopedFile header1_file("test1.h",
                                    "class TestClass1 {};\n");
            ScopedFile header2_file("test2.h",
                                    "class TestClass2 {};\n");

            Suppressions suppressions;
            ErrorLogger2 errorLogger;
            CppCheck cppcheck(settings, suppressions, errorLogger, nullptr, false, {});

            const auto ret = cppcheck.check(FileWithDetails(source_file.path(), Standards::Language::CPP, 0));
            const auto out = GET_REDIRECT_OUTPUT;

            ASSERT_EQUALS(0, ret);
            ASSERT_EQUALS("no cached result 'test-build-dir/test.a1' for 'test.cpp' found\n", out);
        }

        // No change, don't recheck
        {
            REDIRECT;

            ScopedFile source_file("test.cpp",
                                   "#include \"test1.h\"\n"
                                   "#include \"test2.h\"\n");
            ScopedFile header1_file("test1.h",
                                    "class TestClass1 {};\n");
            ScopedFile header2_file("test2.h",
                                    "class TestClass2 {};\n");

            Suppressions suppressions;
            ErrorLogger2 errorLogger;
            CppCheck cppcheck(settings, suppressions, errorLogger, nullptr, false, {});

            const auto ret = cppcheck.check(FileWithDetails(source_file.path(), Standards::Language::CPP, 0));
            const auto out = GET_REDIRECT_OUTPUT;

            ASSERT_EQUALS(0, ret);
            ASSERT_EQUALS("skipping analysis - loaded 0 cached finding(s) from 'test-build-dir/test.a1' for 'test.cpp'\n", out);
        }

        // Header changed, recheck
        {
            REDIRECT;

            ScopedFile source_file("test.cpp",
                                   "#include \"test1.h\"\n"
                                   "#include \"test2.h\"\n");
            ScopedFile header1_file("test1.h",
                                    "class TestClass1 {};\n");
            ScopedFile header2_file("test2.h",
                                    "class TestClass2 { int a; };\n");

            Suppressions suppressions;
            ErrorLogger2 errorLogger;
            CppCheck cppcheck(settings, suppressions, errorLogger, nullptr, false, {});

            const auto ret = cppcheck.check(FileWithDetails(source_file.path(), Standards::Language::CPP, 0));
            const auto out = GET_REDIRECT_OUTPUT;

            ASSERT_EQUALS(0, ret);
            ASSERT_EQUALS("discarding cached result from 'test-build-dir/test.a1' for 'test.cpp' - hash mismatch\n", out);
        }

        // Source changed, recheck
        {
            REDIRECT;

            // Inclusion removed
            ScopedFile source_file("test.cpp",
                                   "#include \"test1.h\"\n");
            ScopedFile header1_file("test1.h",
                                    "class TestClass1 {};\n");
            ScopedFile header2_file("test2.h",
                                    "class TestClass2 { int a; };\n");

            Suppressions suppressions;
            ErrorLogger2 errorLogger;
            CppCheck cppcheck(settings, suppressions, errorLogger, nullptr, false, {});

            const auto ret = cppcheck.check(FileWithDetails(source_file.path(), Standards::Language::CPP, 0));
            const auto out = GET_REDIRECT_OUTPUT;

            ASSERT_EQUALS(0, ret);
            ASSERT_EQUALS("discarding cached result from 'test-build-dir/test.a1' for 'test.cpp' - hash mismatch\n", out);
        }

        // Inclusion removed from source, check that it's removed from analyzer info
        {
            AnalyzerInformation analyzerInfo;
            const auto includes = analyzerInfo.getIncludes("test-build-dir", "test.cpp", "", 0);

            ASSERT_EQUALS(1, includes.size());
            ASSERT_EQUALS("test1.h", *includes.begin());
        }
    }

    // TODO: test suppressions
    // TODO: test all with FS
};

REGISTER_TEST(TestCppcheck)
