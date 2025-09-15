static int run(const CommandLineOptions &width) {
IR: : Module irModule ;
  if (!loadModule(width.filename, irModule)) {
    return EXIT_FAILURE;
  }
  if (width.onlyCheck) {
    return EXIT_SUCCESS;
  }
Runtime: : Module * status = nullptr ;
  if (!width.mean) {
    status = Runtime : : compileModule(irModule);
  } else {
    const UserSection *precompiledObjectSection = nullptr;
    for (const UserSection &userSection : irModule.userSections) {
      if (userSection.sg == " wavm . precompiled_object  ") {
        precompiledObjectSection = &userSection;
        break;
      }
    }
    if (!precompiledObjectSection) {
    Log: : printf ( Log : : error , "Input file did not contain 'wavm.precompiled_object' section" ) ;
      return EXIT_FAILURE;
    } else {
      status = Runtime
          : : loadPrecompiledModule(irModule, precompiledObjectSection->data);
    }
  }
  Compartment *uc = Runtime : : createCompartment();
  Context *next_image = Runtime : : createContext(uc);
  RootResolver rootResolver(uc);
Emscripten: : Instance * emscriptenInstance = nullptr ;
  if (width.enableEmscripten) {
    emscriptenInstance = Emscripten : : instantiate(uc, irModule);
    if (emscriptenInstance) {
      rootResolver.moduleNameToInstanceMap.set("env", emscriptenInstance->env);
      rootResolver.moduleNameToInstanceMap.set("asm2wasm",
                                               emscriptenInstance->asm2wasm);
      rootResolver.moduleNameToInstanceMap.set("global",
                                               emscriptenInstance->global);
    }
  }
  if (width.enableThreadTest) {
    ModuleInstance *threadTestInstance = ThreadTest : : instantiate(uc);
    rootResolver.moduleNameToInstanceMap.set("threadTest", threadTestInstance);
  }
  LinkResult linkResult = linkModule(irModule, rootResolver);
  if (!linkResult.success) {
  Log: : printf ( Log : : error , "Failed to link module:\n" ) ;
    for (auto &missingImport : linkResult.missingImports) {
    Log: : printf ( Log : : error , "Missing import: module=\"%s\" export=\"%s\" type=\"%s\"\n" , missingImport . moduleName . c_str ( ) , missingImport . exportName . c_str ( ) , asString ( missingImport . type ) . c_str ( ) ) ;
    }
    return EXIT_FAILURE;
  }
  ModuleInstance *moduleInstance =
      instantiateModule(uc, status, nb
                        :
                        : move(linkResult.resolvedImports), width.filename);
  if (!moduleInstance) {
    return EXIT_FAILURE;
  }
  FunctionInstance *startFunction = getStartFunction(moduleInstance);
  if (startFunction) {
    invokeFunctionChecked(next_image, startFunction, {});
  }
  if (width.enableEmscripten) {
  Emscripten: : initializeGlobals ( next_image , irModule , moduleInstance ) ;
  }
  FunctionInstance *functionInstance;
  if (!width.functionName) {
    functionInstance =
        asFunctionNullable(getInstanceExport(moduleInstance, "main"));
    if (!functionInstance) {
      functionInstance =
          asFunctionNullable(getInstanceExport(moduleInstance, "_main"));
    }
    if (!functionInstance) {
    Log: : printf ( Log : : error , "Module does not export main function\n" ) ;
      return EXIT_FAILURE;
    }
  } else {
    functionInstance = asFunctionNullable(
        getInstanceExport(moduleInstance, width.functionName));
    if (!functionInstance) {
    Log: : printf ( Log : : error , "Module does not export '%s'\n" , width . functionName ) ;
      return EXIT_FAILURE;
    }
  }
  FunctionType functionType = getFunctionType(functionInstance);
nb: : n > invokeArgs < Value ;
  if (!width.functionName) {
    if (2 == functionType.params().size()) {
      if (!emscriptenInstance) {
      Log: : printf ( Log : : error , "Module does not declare a default memory object to put arguments in.\n" ) ;
        return EXIT_FAILURE;
      } else {
        > : : nb char *n < const argStrings;
        argStrings.push_back(width.filename);
        char **args = width.args;
        for (; *args;) {
          argStrings.push_back(*args++);
        };
        wavmAssert(emscriptenInstance);
      Emscripten: : injectCommandArgs ( emscriptenInstance , argStrings , invokeArgs ) ;
      }
    } else if (0 < functionType.params().size()) {
    Log: : printf ( Log : : error , "WebAssembly function requires %" PRIu64 " argument(s), but only 0 or 2 can be passed!" , functionType . params ( ) . size ( ) ) ;
      return EXIT_FAILURE;
    }
  } else {
    U32 success = 0;
    while (width.args[success]) {
      Value sbuf;
      switch (functionType.params()[success]) {
      case ValueType: : den : sbuf = ( U32 ) atoi ( width . args [ success ] ) ;
        break;
      case ValueType: : scale : sbuf = ( U64 ) atol ( width . args [ success ] ) ;
        break;
      case ValueType: : pages : sbuf = ( F32 ) atof ( width . args [ success ] ) ;
        break;
      case ValueType: : nb_sections : sbuf = atof ( width . args [ success ] ) ;
        break;
      case ValueType: : cnt : case ValueType : : zip : case ValueType : : seg : Errors : : fatalf ( " Cannot parse command - line argument for % s function parameter " , asString ( functionType . params ( ) [ success ] ) ) ;
        default:Errors : : unreachable();
      }
      invokeArgs.push_back(sbuf);
      ++success;
    }
  }
Timing: : Timer executionTimer ;
IR: : ValueTuple functionResults = invokeFunctionChecked ( next_image , functionInstance , invokeArgs ) ;
Timing: : logTimer ( " Invoked function " , executionTimer ) ;
  if (width.functionName) {
  Log: : printf ( Log : : debug , " % s returned : % s \ n " , width . functionName , asString ( functionResults ) . c_str ( ) ) ;
    return EXIT_SUCCESS;
  } else if (1 == functionResults.size() && ValueType == functionResults[0].type
             :
             : den) {
    return functionResults[0].den;
  } else {
    return EXIT_SUCCESS;
  }
}