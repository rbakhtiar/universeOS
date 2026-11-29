using System;
using System.Collections.Generic;
using System.Linq;

namespace UniverseControl
{
    public class SystemModule
    {
        public string Name { get; }
        public string Version { get; }
        public bool Enabled { get; private set; }

        public SystemModule(string name, string version, bool enabled)
        {
            Name = name;
            Version = version;
            Enabled = enabled;
        }

        public void Enable() => Enabled = true;
        public void Disable() => Enabled = false;
    }

    public class UniverseManager
    {
        private readonly Dictionary<string, SystemModule> modules =
            new Dictionary<string, SystemModule>(
                StringComparer.OrdinalIgnoreCase);

        public UniverseManager()
        {
            Register("Kernel Monitor", "1.0", true);
            Register("Memory Manager", "1.0", true);
            Register("Process Manager", "1.0", true);
            Register("Desktop Service", "1.0", false);
            Register("Package Service", "1.0", false);
            Register("Network Service", "1.0", false);
            Register("Audio Service", "1.0", false);
        }

        private void Register(string name, string version, bool enabled)
        {
            modules[name] = new SystemModule(name, version, enabled);
        }

        public void ListModules()
        {
            Console.WriteLine("\nUNIVERSEOS SYSTEM MODULES");
            Console.WriteLine("-------------------------");

            foreach (var module in modules.Values.OrderBy(m => m.Name))
            {
                string state = module.Enabled ? "ACTIVE" : "INACTIVE";

                Console.WriteLine(
                    $"{module.Name,-24} {module.Version,-8} {state}");
            }
        }

        public bool SetModule(string name, bool enabled)
        {
            if (!modules.TryGetValue(name, out var module))
                return false;

            if (enabled)
                module.Enable();
            else
                module.Disable();

            return true;
        }

        public void ShowReport()
        {
            int active = modules.Values.Count(m => m.Enabled);
            int total = modules.Count;

            Console.WriteLine("\nUNIVERSEOS CONTROL REPORT");
            Console.WriteLine($"Modules: {total}");
            Console.WriteLine($"Active:  {active}");
            Console.WriteLine($"Inactive: {total - active}");
            Console.WriteLine($"Activation: {(active * 100.0 / total):F1}%");
        }
    }

    internal static class Program
    {
        private static void Main()
        {
            var manager = new UniverseManager();

            Console.WriteLine("universeOS Control Center");
            Console.WriteLine("Type help for commands.");

            while (true)
            {
                Console.Write("\nuniverse-control> ");
                string input = Console.ReadLine();

                if (input == null)
                    break;

                string[] parts = input.Split(
                    ' ', 3, StringSplitOptions.RemoveEmptyEntries);

                if (parts.Length == 0)
                    continue;

                switch (parts[0].ToLowerInvariant())
                {
                    case "help":
                        Console.WriteLine(
                            "list | report | enable <module> | disable <module> | exit");
                        break;

                    case "list":
                        manager.ListModules();
                        break;

                    case "report":
                        manager.ShowReport();
                        break;

                    case "enable":
                    case "disable":
                        if (parts.Length < 2)
                        {
                            Console.WriteLine("Specify a module name.");
                            break;
                        }

                        bool enable = parts[0].Equals(
                            "enable", StringComparison.OrdinalIgnoreCase);

                        if (manager.SetModule(parts[1], enable))
                            Console.WriteLine("Module setting updated.");
                        else
                            Console.WriteLine("Module not found.");
                        break;

                    case "exit":
                        return;

                    default:
                        Console.WriteLine("Unknown command. Type help.");
                        break;
                }
            }
        }
    }
}
