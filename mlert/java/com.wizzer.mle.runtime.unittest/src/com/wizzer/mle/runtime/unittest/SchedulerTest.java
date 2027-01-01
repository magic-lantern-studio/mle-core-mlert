/**
 * SchedulerTest.java
 * Created on August 13, 2004
 */

// COPYRIGHT_BEGIN
//
//  Copyright (C) 2000-2007  Wizzer Works
//
//  Wizzer Works makes available all content in this file ("Content").
//  Unless otherwise indicated below, the Content is provided to you
//  under the terms and conditions of the Common Public License Version 1.0
//  ("CPL"). A copy of the CPL is available at
//
//      http://opensource.org/licenses/cpl1.0.php
//
//  For purposes of the CPL, "Program" will mean the Content.
//
//  For information concerning this Makefile, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// Declare packages.
package com.wizzer.mle.runtime.unittest;

// Import standard Java packages.
import java.lang.management.ManagementFactory;
import java.util.Collections;
import java.util.HashSet;
import java.util.Set;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

// Import JUnit packatges.
import junit.framework.TestCase;

// Import Magic Lantern Runtime packges.
import com.wizzer.mle.runtime.scheduler.MlePhase;
import com.wizzer.mle.runtime.scheduler.MleScheduler;
import com.wizzer.mle.runtime.scheduler.MleTask;


/**
 * This class is a unit test for com.wizzer.mle.runtime.scheduler.MleScheduler.
 */
public class SchedulerTest extends TestCase
{
    private static final int m_numPhases = 4;
    private static final int m_numTasks = 5;

    protected static class ThreadTest1 extends Thread
	{
        public void run()
        {
            for (int i = 0; i < 10; i++)
            {
                System.out.print("Thread Test 1: ");
                System.out.println(i);
            }
        }
    }
    
    protected static class ThreadTest2 extends Thread
	{
        public void run()
        {
            for (int i = 0; i < 10; i++)
            {
                System.out.print("Thread Test 2: ");
                System.out.println(i);
            }
        }
    }
    
    protected static class ThreadTest3 extends Thread
	{
        public void run()
        {
            for (int i = 0; i < 10; i++)
            {
                System.out.print("Thread Test 3: ");
                System.out.println(i);
            }
        }
    }
    
    protected static class ThreadTest4 extends Thread
	{
        public void run()
        {
            for (int i = 0; i < 10; i++)
            {
                System.out.print("Thread Test 4: ");
                System.out.println(i);
            }
        }
    }
    
    protected static class ThreadTest5 extends Thread
	{
        public void run()
        {
            for (int i = 0; i < 10; i++)
            {
                System.out.print("Thread Test 5: ");
                System.out.println(i);
            }
        }
    }

    /**
	 * Constructor for DwpWriterTest.
	 * 
	 * @param name The name of the unit test.
	 */
	public SchedulerTest(String name)
	{
		super(name);
	}

	/**
	 * Executes the test runner.
	 * 
	 * @param args Command line arguements.
	 */
	public static void main(String[] args)
	{
		junit.textui.TestRunner.run(SchedulerTest.class);
	}

	/**
	 * Set up the test case.
	 * 
	 * @see TestCase#setUp()
	 */
	protected void setUp() throws Exception
	{
		super.setUp();
	}

	/**
	 * Tear down the test case.
	 * 
	 * @see TestCase#tearDown()
	 */
	protected void tearDown() throws Exception
	{
		super.tearDown();
	}

	/**
	 * Test the Scheduler by registering three phases with two tasks to run in each phase.
	 * The scheulder is then run to completion and some of the tasks are removed.
	 */
	public void testScheduler()
	{
        MleScheduler scheduler = new MleScheduler(SchedulerTest.m_numPhases);
        
        /* Register three phases. */
        for (int i = 0; i < 3; i++)
        {
            String str1 = new String("Test Phase ");
            Integer phaseId = Integer.valueOf(i+1);
            String name = str1.concat(phaseId.toString());
            MlePhase phase = new MlePhase(name,SchedulerTest.m_numTasks);
            MleTask task;

            /** Create and register task 1 */
            Thread one = new SchedulerTest.ThreadTest1();
            task = new MleTask(one,"Test 1");
            phase.addTask(task);
            
            /** Create and register task 2 */
            Thread two = new SchedulerTest.ThreadTest2();
            task = new MleTask(two,"Test 2");
            phase.addTask(task);
            
            /** Register phase */
            scheduler.addPhase(phase);
        }
        
        /* Print number of registered phases. */
        System.out.print("Number of scheduled phases: ");
        System.out.println(scheduler.getNumberOfPhases());
        
        System.out.println("*** Test 1 ***");

        TestCase.assertEquals(3,scheduler.getNumberOfPhases());
        for (int i = 0; i < 3; i++)
        {
            MlePhase phase = scheduler.getPhase(i);
            TestCase.assertEquals("Test Phase " + (i+1),phase.getName());
            MleTask task1 = phase.getTask(0);
            TestCase.assertEquals("Test 1",task1.getName());
            MleTask task2 = phase.getTask(1);
            TestCase.assertEquals("Test 2",task2.getName());
        }
        
        /* Print tasks. */
        scheduler.dump();
        
        /* Invoke tasks, that is execute them. */
        scheduler.run();
        
        /* Delete task 2 from each phase. */
        for (int i = 0; i < 3; i++)
        {
            String str1 = new String("Test Phase ");
            Integer phaseId = Integer.valueOf(i+1);
            String name = str1.concat(phaseId.toString());
            MlePhase phase = scheduler.getPhase(name);
            
            if (phase != null)
                phase.deleteTask("Test 2");
        }
        
        System.out.println("*** Test 2 ***");

        TestCase.assertEquals(3,scheduler.getNumberOfPhases());
        for (int i = 0; i < 3; i++)
        {
            MlePhase phase = scheduler.getPhase(i);
            TestCase.assertEquals("Test Phase " + (i+1),phase.getName());
            MleTask task1 = phase.getTask(0);
            TestCase.assertEquals("Test 1",task1.getName());
            MleTask task2 = phase.getTask(1);
            TestCase.assertNull(task2);
        }

        /* Print tasks. */
        scheduler.dump();
        
        /* Invoke tasks, that is execute them. */
        scheduler.run();

	}

    // Sleep for a while.
    private static void pause(long milliseconds)
    {
        try
        {
            Thread.sleep(milliseconds);
        } catch (InterruptedException ex)
        {
            TestCase.fail("Interrupted");
        }
    }

    // Run one pass of the scheduler, and fail if it does not end.
    private static void runWithin(final MleScheduler scheduler, long milliseconds)
        throws InterruptedException
    {
        Thread title = new Thread()
        {
            public void run()
            {
                scheduler.run();
            }
        };
        title.setDaemon(true);
        title.start();
        title.join(milliseconds);
        TestCase.assertFalse("The scheduler hangs",title.isAlive());
    }

    /**
     * Test that a task can stop the scheduler before the next phase.
     */
    public void testExitOkFromTask() throws Exception
    {
        final MleScheduler scheduler = new MleScheduler();
        final AtomicInteger count = new AtomicInteger();
        MlePhase first = new MlePhase("First");
        MlePhase second = new MlePhase("Second");
        scheduler.addPhase(first);
        scheduler.addPhase(second);
        first.addTask(new MleTask(new Runnable()
        {
            public void run()
            {
                scheduler.setExitOk();
            }
        },"Quit"));
        second.addTask(new MleTask(new Runnable()
        {
            public void run()
            {
                count.incrementAndGet();
            }
        },"Never"));

        runWithin(scheduler,10000);
        TestCase.assertEquals(0,count.get());
    }

    /**
     * Test that a task can add a task to its own phase and delete itself.
     */
    public void testChangePhaseFromTask() throws Exception
    {
        final MleScheduler scheduler = new MleScheduler();
        final MlePhase phase = new MlePhase("Phase");
        final AtomicInteger count = new AtomicInteger();
        scheduler.addPhase(phase);
        phase.addTask(new MleTask(new Runnable()
        {
            public void run()
            {
                phase.addTask(new MleTask(new Runnable()
                {
                    public void run()
                    {
                        count.incrementAndGet();
                    }
                },"Added"));
                phase.deleteTask("Changer");
            }
        },"Changer"));

        runWithin(scheduler,10000);
        TestCase.assertEquals(0,count.get());
        TestCase.assertEquals(1,phase.getNumberOfTasks());
        TestCase.assertEquals("Added",phase.getTask(0).getName());
        runWithin(scheduler,10000);
        TestCase.assertEquals(1,count.get());
    }

    /**
     * Test that the tasks of a phase run at the same time.
     */
    public void testTasksRunAtTheSameTime() throws Exception
    {
        final CountDownLatch met = new CountDownLatch(2);
        final AtomicInteger count = new AtomicInteger();
        MleScheduler scheduler = new MleScheduler();
        MlePhase phase = new MlePhase("Phase");
        scheduler.addPhase(phase);
        for (int i = 0; i < 2; i++)
        {
            phase.addTask(new MleTask(new Runnable()
            {
                public void run()
                {
                    met.countDown();
                    try
                    {
                        // Both tasks are here, or this fails.
                        if (met.await(10,TimeUnit.SECONDS))
                            count.incrementAndGet();
                    } catch (InterruptedException ex)
                    {
                        // The count shows it.
                    }
                }
            },"Meet"));
        }
        runWithin(scheduler,20000);
        TestCase.assertEquals(2,count.get());
    }

    /**
     * Test that waiting for a task does not keep the processor busy.
     */
    public void testWaitingUsesNoProcessorTime()
    {
        MlePhase phase = new MlePhase("Phase");
        phase.addTask(new MleTask(new Runnable()
        {
            public void run()
            {
                pause(500);
            }
        },"Sleeper"));
        long before = ManagementFactory.getThreadMXBean().getCurrentThreadCpuTime();
        phase.run();
        long used = ManagementFactory.getThreadMXBean().getCurrentThreadCpuTime() - before;
        TestCase.assertTrue("Used " + used + " ns",used < 250000000L);
    }

    /**
     * Test that a task can be used without a phase or a scheduler.
     */
    public void testTaskWithoutPhase()
    {
        final AtomicInteger count = new AtomicInteger();
        MleTask task = new MleTask(new Runnable()
        {
            public void run()
            {
                pause(50);
                count.incrementAndGet();
            }
        },"Alone");
        TestCase.assertFalse(task.isRunning());
        // Not invoked: there is nothing to wait for.
        task.waitUntilDone();
        for (int i = 1; i <= 3; i++)
        {
            task.invoke();
            TestCase.assertTrue(task.isRunning());
            task.waitUntilDone();
            TestCase.assertFalse(task.isRunning());
            TestCase.assertEquals(i,count.get());
            TestCase.assertNull(task.getException());
        }
    }

    /**
     * Test that the thread has the name of the task, and that threads are
     * used again.
     */
    public void testThreadsAreNamedAndReused()
    {
        final Set<Thread> threads = Collections.synchronizedSet(new HashSet<Thread>());
        final AtomicInteger named = new AtomicInteger();
        for (int i = 0; i < 20; i++)
        {
            final String name = "Task " + i;
            MleTask task = new MleTask(new Runnable()
            {
                public void run()
                {
                    threads.add(Thread.currentThread());
                    if (name.equals(Thread.currentThread().getName()))
                        named.incrementAndGet();
                }
            },name);
            task.invoke();
            task.waitUntilDone();
            // Give the thread the time to become idle.
            pause(10);
        }
        TestCase.assertEquals(20,named.get());
        TestCase.assertTrue("Used " + threads.size() + " threads",threads.size() < 10);
    }

    /**
     * Test that an exception in a task is kept, and does not stop the phase.
     */
    public void testExceptionInTask()
    {
        final RuntimeException failure = new IllegalStateException("Expected by testExceptionInTask");
        final AtomicInteger count = new AtomicInteger();
        MlePhase phase = new MlePhase("Phase");
        MleTask bad = new MleTask(new Runnable()
        {
            public void run()
            {
                throw failure;
            }
        },"Bad");
        phase.addTask(bad);
        phase.addTask(new MleTask(new Runnable()
        {
            public void run()
            {
                count.incrementAndGet();
            }
        },"Good"));
        phase.run();
        TestCase.assertSame(failure,bad.getException());
        TestCase.assertFalse(bad.isRunning());
        TestCase.assertEquals(1,count.get());
    }

    /**
     * Test the search by name among unnamed tasks and phases.
     */
    public void testUnnamed()
    {
        MleTask named = new MleTask(new ThreadTest1(),"Named");
        MlePhase phase = new MlePhase();
        phase.addTask(new MleTask(new ThreadTest1()));
        phase.addTask(named);
        TestCase.assertSame(named,phase.getTask("Named"));
        TestCase.assertNull(phase.getTask("Missing"));

        MleScheduler scheduler = new MleScheduler();
        MlePhase other = new MlePhase("Other");
        scheduler.addPhase(phase);
        scheduler.addPhase(other);
        TestCase.assertSame(other,scheduler.getPhase("Other"));
        TestCase.assertNull(scheduler.getPhase("Missing"));
    }
}
